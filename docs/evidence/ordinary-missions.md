# Ordinary mission generation and lifecycle

Read-only native recovery begun 2026-11-14. This extends the existing
[board](mission-board.md), [mission detail](mission-details.md) and
[mail completion](mission-mail.md) evidence. The
[implementation plan](../MISSIONS_PLAN.md) separates recovered behavior from
proposed standalone APIs. The mappings below separate storage, generation and runtime scope.
MS8's [File Deleter and named-file deletion implementation](file-deleter.md)
adds the tool, deferred claim lifecycle and mixed initial/live generation, checked
through default/custom paid UI and fresh-process restoration.

## Reference and scope

Project `/Users/alex/Uplink.gpr`, exact program `/Linux/uplink.bin.x86`,
x86:LE:32:default/gcc, image base `0x08048000`, 6,710 functions, analyzed true.
Ghidra 12.2/MCP 7.0.0 responds through PID 9614. Manager status, instances and
doctor were checked; doctor retains its known basename/qualified-path mismatch,
while exact-program MCP reads succeed. Imported metadata and a fresh disk hash
agree on SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Function reads retain revision `1792877132011:770c9b27:3`, unsaved false.
The standalone source baseline is `1c37442`. No annotations, repairs, native execution or retail content
imports were performed.

## Where offers come from

| Qualified function | Address | Observed contract |
| --- | --- | --- |
| WorldGenerator::GenerateRandomWorld | 0x0815abb0 | Generate 30 companies, seven banks, 50 people and 30 agents, then attempt 20 ordinary missions before assigning company bosses/admins. These are attempts, not a guarantee of 20 offers. |
| Game::NewGame | 0x0805b6f0 | Generate the world, then warm it toward 24 March 2010. Each warm-up iteration updates the world, advances one day plus randomized hours/minutes, and independently attempts starter A/B with RandomNumber(5)==0. |
| MissionGenerator::Initialise | 0x0813f020 | Build a probability object for each Uplink rank 0..16, supplying weights for mission types 0..10. |
| MissionGenerator::GenerateMission() | 0x0813ef70 | Choose a type from the player's rank-indexed probability object, then generate it for a random company. |
| MissionGenerator::GenerateMission(int) / GenerateMission(int,Company*) | 0x0813ef50 / 0x0813ee60 | Pick employer, then dispatch the type. Default/type 0 and unhandled type 9 return no job. A null result must not automatically become a retry. |
| WorldGenerator::GenerateSimpleStartingMissionA/B | 0x0815a520 / 0x0815a450 | Repeatedly pick an employer and low-security type-2 target with a different owner. Generate single-file theft/deletion respectively, then set minimum viewing rank to 2. |
| WorldGenerator::GetRandomCompany | 0x08154c80 | Choose from the company tree's converted index array; exclude Player, Government, Uplink, Sample Company, plot companies and companies with type zero. SetTYPE proves the checked +0x17c field. |
| WorldGenerator::GetRandomComputer(int) | 0x0815a0d0 | Filter the converted computer index array by type mask, targetable and running, excluding Government. Externally open is not checked. If none remain, generate a computer for a random company. |
| WorldGenerator::GetRandomLowSecurityComputer | 0x0815a400 | Repeatedly select a computer until no proxy/firewall is running and trace action is at most 7. This is not a trace-speed comparison. |
| MissionGenerator::Generate_StealFile / Generate_DestroyFile | 0x0813ed20 / 0x0813dad0 | RandomNumber(2) selects single-file/low-security target or all-files/broader target. An employer/target-owner match returns no job rather than rerolling. |

In the pinned program at revision `1792877132011:57ded7a6:3`, the ordinary
dispatcher draws the rank-weighted kind before `GenerateMission(int)`
`0x0813ef50` selects the employer. Within that dispatch, kind 6 calls
`Generate_TraceUser` `0x0812f060`, which returns null without consuming RNG.
Kinds 0 and 9 return null directly from the switch. An investigation from a
breach, completed mission, transfer
or LAN catch comes from a separate factory and can create an actual type-6
attempt. The [startup sequence](session-start-date.md#native-world-warm-up)
distinguishes the 20 rank-weighted attempts from the two starter calls.

The BBS page and CompanyUplink::Update `0x08103310` generate nothing. The
constructor's empty list is not the native playable world's initial board.
Converted BTree order is not automatically lexicographic order. Replacing the
candidate population or iteration order changes random choices.

### Explicit dispatch of unweighted mission kinds

The pinned Linux tables at `0x081b8580 + kind * 0x60` assign zero
weight to kinds 0, 6 and 9 at all 17 ranks. Each rank's weights add to
100. The stock rank selector therefore supplies none of those three
kinds through a weighted interval. All 187 rank weights match the table
in the base pack's `mission_generation.lua`.

A headless fixture called `MissionGenerator::GenerateMission(int)` at
`0x0813ef50` with each of the three kinds. The native employer selector
first rejected the Player company, then selected the eligible company.
Each call used those two employer draws, returned null, and left the
board and scheduler empty. The probe used samples away from rounding
boundaries.

#### Weighted no-offer endpoints across builds

The Windows initializer at `0x00473670` and Linux x86-64 initializer
at `0x004db580` load the same 187 values as the pinned Linux x86 and
macOS tables. All 17 rank totals are 100. The sampler arithmetic
determines whether an endpoint can fall outside those weights.

Windows x86 `0x004a5540` divides the CRT sample by 32,767 in x87,
multiplies by 100 and truncates. This path has no cap at 99. Sample
32,767 therefore returns kind 0 on every rank. The caller at
`0x00481233` still selects the employer at `0x0048123a`, then the
switch at `0x00480cf0` returns no offer. Explicit kinds 6 and 9 also
reach the empty switch branch. Linux x86-64 dispatch `0x004db3a0`
returns null for 0 and 9 and routes 6 to the null factory
`0x004cc230`.

Linux x86-64 `0x0040ed20` converts the raw integer to binary32,
multiplies by 2⁻³¹ and 100 in binary32, and truncates.
Its constants and rounding steps match macOS `0x10000a510`. The top
64 possible input values round to 100 in those conversions. The
selector returns kind 0. The Linux x86-64 caller draws an employer at
`0x004db4d3`, as does the macOS caller at `0x100104240`. The extended
Linux x86 conversion keeps every 31-bit sample below bucket 100.

| Rank | Raw sample | Native result | Comparison |
| ---: | ---: | --- | --- |
| 1 | 13,107 | Windows bucket 40, deletion | Using divisor 32,768 gives bucket 39, theft |
| 0 | 32,767 | Windows bucket 100, no offer | Using divisor 32,768 gives bucket 99, records |
| 0 | 644,245,094 | macOS and Linux x86-64 bucket 30, deletion | Linux x86 bucket 29, theft |
| 0 | 2,147,483,584 | macOS and Linux x86-64 bucket 100, no offer | Linux x86 bucket 99, records |

Static disassembly and a host replay measured all 14 distinct cumulative
boundaries. The Windows replay checked all 32,768 raw inputs at each
rank. A Lua probe checked 83 boundary samples across all 17 ranks against
the bundled selector's Linux x86 arithmetic. These checks isolate the
rank draw and dispatch. They leave the platform's world RNG and offer
constructors outside the replay.

##### macOS endpoint dispatch replay

A read-only Ghidra replay on macOS used `/macOS/Uplink` 1.6.9, revision
`1792887617858:aebc3458:3`, with SHA-256
`05d9fbee1da9aa4690354ceee20fc9c1d1df7a5103dab9568be6a7931994386c`.
The probe read the retail weights at the table addresses used by
`0x100103f40` and entered ordinary generation at `0x100104200`.
It supplied the world and company index lookups, allocator and CRT
calls. The company index contained Player followed by one eligible
employer.

At each of the 17 ranks, samples 2,147,483,584 and 2,147,483,647
produced bucket 100 at `0x10000a540`. The employer selector
`0x10012f130` rejected Player on its first draw and returned the
eligible company on its second. The switch at `0x100104280` received
kind 0 and returned null. All 34 calls consumed exactly three draws,
including the rank draw. A control at each rank supplied sample
2,147,483,583. All 17 controls used the same employer draws and
reached the final nonzero kind at bucket 99. The probe stopped at
the switch entry for these controls.

This compares the macOS endpoint through the employer selection and
the empty switch branch. The default standalone rule follows the pinned
Linux x86 conversion above.

#### Missing record services in type-4 offers

Replay `replay-om2s8don` ran the compiled Linux x86 dispatcher at `0x0813a850`
with an employer already selected. The world lookup at `0x081706a0` returned
null for the fixed database name. The replay recorded the assertion and stopped
at the deliberate write to address zero. The Ghidra revision was
`1792877132011:0c9fe5fc:15`.

| Service | Constructor | Assertion store |
| --- | --- | --- |
| Academic | `0x08138f10` | `0x08139cb6` |
| Social Security | `0x081380e0` | `0x08138bce` |
| Criminal | `0x08136de0` | `0x08137cab` |

All three paths consumed one family draw and twelve difficulty draws before
the lookup. The assertion preceded the payment, subtype, record and backdate
draws. The base rule retains the same consumed draws and ends the attempt
without an offer when its saved role is unavailable. The three record generation
contracts compare RNG, offer IDs and the unchanged world in initial and live
fixtures, including after encoding and reopening the result.

#### Empty record pools in type-4 offers

A read-only replay of the pinned GOG Linux x86 game on macOS entered
`MissionGenerator::Generate_ChangeData` at `0x0813a850` with an employer
already selected. The fixture gave each named in-game database an empty
record bank. The compiled factories built the queries and ran
`RecordBank::GetRandomRecord` at `0x0811d4f0` and
`RecordBank::GetRecords` at `0x0811cfe0`. The harness supplied raw libc
samples and adapted world lookups, allocation and formatting.

| Selected route | Draws from family selection through null return |
| --- | ---: |
| Academic degree improvement | 27 |
| Academic qualification | 28 |
| Social Security identity | 27 |
| Criminal conviction removal | 27 |

Each route consumed the family draw, twelve draws each for difficulty
and payment, the acceptance draw and the subtype draw. The academic
qualification route also selected the qualification before looking up
records. An empty result skipped the record index and backdate draws.
All four calls returned null without constructing or publishing a mission.

The standalone academic, social and criminal generation contracts cover
empty banks in both initial and live attempts. Their independent vectors
check the final RNG state, next mission ID and published offers.

#### Player record selection in type-4 offers

The pinned Linux x86 dispatcher at `0x0813a850` was replayed for all
four academic, two Social Security and three criminal subtypes with
an employer already selected. Each compiled query handed off to a
fixture with two matching records. `RecordBank::GetRandomRecord` at
`0x0811d4f0` used one scaled draw to select either record. The
selected record's `Name` was compared with the registered name at
`Player+0x260` using `strcmp`.

All nine subtypes returned null when the selected name matched the
Player. Each consumed 28 draws from family selection through the
return, except the academic qualification subtype, which consumed 29.
The factory made one selection and stopped before person lookup,
mission construction or backdating. The other-name controls used
the same draw counts and reached `World::GetPerson` at `0x08170870`,
where the replay stopped. Adapters supplied the filtered lists,
record fields and raw samples.

The standalone generation contracts compare the board, next ID and
RNG against independent vectors for Player records in all three
families. They also check the retained record banks and reopen the
generated state through the save codec.

### Plot-company opening

`WorldGenerator::GenerateAll` `0x08162650` generates the specific world and
Player, then the random world and its initial mission attempts, then loads
dynamic assets. On return, `Game::NewGame` calls `PlotGenerator::Initialise`
`0x081514f0`. The order below comes from that initializer in the pinned
Linux x86 program at revision `1792877132011:57ded7a6:3`.

| Initializer | Address | World changes |
| --- | --- | --- |
| ARC | `0x08150dc0` | Register type 2, size 50, growth 10, alignment -100. Create public, internal, mainframe and LAN computers in that order. Attach the 600-difficulty cypher as mainframe page 7, returning to page 0. Select the boss, mark that person untargetable, then select and mark the administrator. Mark the four computers untargetable, generate eight untargetable access terminals, create the company mailbox at the public computer, then call `Grow(0)`. |
| Andromeda | `0x08151140` | Generate one location and register an untargetable ordinary computer owned by ARC with trace speed 20 and trace action 1. `NameGenerator::GenerateAccessTerminalName` `0x0813f960` supplies the raw name `Andromeda Access Terminal`. Its public welcome leads to a menu with three message pages, each returning to that menu. There is no separate Andromeda company birth in this function. |
| Arunmor | `0x08150a30` | Same computer order, cypher, actor changes, eight terminals and mailbox as ARC. Type 2, size 50, growth 10, alignment 0. |
| Darwin Research Associates | `0x08150750` | Register type 4, size 20, growth 10, alignment 0. Create and mark the four computers untargetable in the same order, then generate three untargetable access terminals. Select boss and administrator after the terminals. Both remain eligible for later targeting. Create the mailbox and call `Grow(0)`. The initializer adds no cypher page. |

`GetRandomPerson` `0x08156ed0` builds its ordered cohort from the person
tree on every call, retains targetable people with status zero and scales the
pool draw at `0x08157041`. An empty cohort creates a person. Ordinary
administrator replacement uses the same selector at `0x0815716b` and
`0x0815725f`. ARC and Arunmor retire their selected boss before building the
next cohort. Darwin uses the same eligibility conditions for both selections.

The [selected plot-company initializer](../content/world.md#plot-company-startup)
runs after the mounted LANs. It maps the mainframe page-7 registration to a
third challenge in the shared high-security controller and retains the 600
difficulty. Andromeda's birth is saved as a named computer with the ARC
affiliation. Its native welcome at page 0 goes to menu page 1. The rows lead
to beliefs at page 3, people at page 2 and support at page 4, in that order.
Each message's next page returns to page 1 through the shared
[message screen callbacks](internal-services-help.md#native-reference).
The [standalone bulletin](../content/authentication.md#andromeda-bulletin)
uses this page order with original English captions and opens directly from
the same saved terminal facts.

The initializer then calls `Run_Act1Scene1` `0x0814d4c0`. It stores `0x3e4ccccd`
at plot offset `+0x250`, the global Revelation version read by
`PlotGenerator::GetVersion_Revelation` `0x08143f00`. The scene constructs a
`RunPlotSceneEvent` `0x0816dce0`, sets act 1 and scene 2 through `0x0816d8b0`,
and inserts it with `EventScheduler::ScheduleEvent` `0x08169de0`. The deadline is
midnight on 25 March 2010 plus one `RandomNumber(12)` hour draw. The insertion
walks past existing equal-date events. The draw and event precede the
[world warm-up](session-start-date.md#native-world-warm-up). The [standalone opening](../content/sessions.md#opening-campaign-state)
saves the version and event identity before warm-up.
`PlotGenerator::Run_Scene` at `0x081503d0` saves the act and scene before
dispatching. Revision `1792877132011:57ded7a6:28` confirms that its Act 1
scene 1 arm calls `Run_Act1Scene1`. The handler writes only Revelation
and inserts a scene 2 deadline on every call. `PlotGenerator::Initialise`
`0x081514f0` calls it directly, bypassing the phase write in `Run_Scene`.

<a id="scaled-inquiry-draws"></a>
In Linux x86 revision `1792877132011:0c9fe5fc:4`, `Run_Act1Scene1`
`0x0814d4c0` calls `NumberGenerator::RandomNumber(12)` at `0x08143e80`.
New Game and the scene dispatcher both reach this call. The supported
inquiry callbacks for scenes 2–5, 7 and 8 and the Act 2 scene 1 closure
all use the same scaler when drawing a successor hour. Scene 4 at
`0x0814c7c0` also calls `GetRandomLocation` at `0x08154e50` three times
before it draws the hour. That helper scales by the count of locations in
address-tree order. The bundled opening and inquiry rules use the
[Linux conversion](session-start-date.md#bounded-draw-arithmetic-across-builds)
on the portable stream. Startup checks verify the opening hour, parallel
scene deadlines, log sources and the successor dates across reopening.

`Run_Act1Scene2` `0x0814cd40` creates Uplink news and selects the first two
status-zero agents in descending [raw Uplink score](gateway-seizure.md#terminal-calculation)
at `+0x210`. `BTree<Person*>::RecursiveConvertToDArray` `0x080ac8b0` visits the
node, then its left and right branches. A later visited agent precedes an
equal score already in the list. The scene reads both positions without a
short-cohort guard. It stores the runner-up at `+0x0c` and the leader at `+0x8c`,
then looks up the leader's personal computer by the name produced by
`NameGenerator::GeneratePersonalComputerName` `0x0813f660`. The successful path
installs a fixed-password page at difficulty 50, a menu and separate Files
and mail pages. It leaves the file bank unchanged and schedules scene 3 for the current date plus four days and a
`RandomNumber(12)` hour draw. If the personal computer is missing,
`PlotGenerator::UplinkIncompatibleSaveGameAssert` `0x08145050` sends a message
through `MessageIncompatibleSaveGame` `0x08144f10`. The news and both names have
already been recorded. This branch skips the page changes, hour draw and
scene 3 insertion. The [personal-computer layout](../content/authentication.md#plot-personal-computer)
maps the successful branch's password, Files and close-only Mail settings pages
to existing controllers. The selected scene contract exposes raw Agent status,
score and name-tree order, plus checked updates to the existing personal
computer. A synthetic scene exercises those updates through the scheduler,
rollback, saved reopen, and authentication UI. The default scene now runs
from the generated first save. It uses original news, notice and password
content and schedules its successor. Native home construction
`0x081565f0` leaves the embedded bank at its default empty capacity. Standalone
represents that bank with zero capacity when opening Files for the first time.
An incompatible or missing home takes the notice path. A short cohort also
receives the notice without recording roles. The startup check covers the
missing-computer branch and guards the successor draw. The
[scene 3 check](../content/sessions.md#first-campaign-scene) resumes
that deadline and records news using the saved alias.

The macOS 1.6.9 handler at `0x10011c200` in `/macOS/Uplink`, revision
`1792887617858:2b0e7620:3`, uses a different traversal. Its converter
`0x10006ac40` visits the left branch, the node, then the right branch.
The handler scans those entries forward and inserts a later status-zero Agent
ahead of an equal score, using a signed comparison at Agent offset `+0x264`.
It saves the runner-up at plot offset `+0x10` and the lead at `+0x90`.
The successful home lookup still installs difficulty 50 and schedules Act 1
scene 3 after four days and one draw with bound 12. The default pack follows
the Linux preorder. Its startup check gives two Agents equal top scores in
a case where the traversal changes the selected roles.

#### Campaign compatibility notices

Linux `PlotGenerator::MessageIncompatibleSaveGame` at `0x08144f10` and
macOS `0x10012a540` set the raw sender to `Problems@UplinkCorporation.net`
and send to `PLAYER`. Both scene and reply paths use the helper. For
example, a missing ShinyHammer target reaches it through Linux
`0x0814eaa0` and macOS `0x1001249e0`. Ghidra revisions
`1792877132011:57ded7a6:28` and `1792887617858:2b0e7620:81`.

A windowed macOS 1.6.9 probe called the notice helper on a private copy
of the ShinyHammer save, used the resulting sender as the reply address,
and submitted it through `Message::Send` at `0x10013b8d0`. The message
bounced from the mail server as an unknown recipient. The assignment
remained active. The standalone checks cover a missing dependency from
each default provider, the saved sender and the reply bounce.

#### macOS inquiry handoff

A windowed macOS 1.6.9 run loaded a copy of the registered test profile
through `App::LoadGame` at `0x100002020`. All file-backed Mach-O sections
of the re-signed executable match the imported retail binary. The probe
set the clock to one second after each saved deadline at scheduler entry
`0x1001427f0`.

Scene 2 published the bulletin before visiting 30 active Agents in name
order. The lead scored 600. Two Agents scored 220, and the later visit
became runner-up. The home installation used difficulty 50. A zero hour
draw scheduled scene 3 for 29 March at 11:00:01. After saving through
`0x1000024d0` and loading again, both roles and the exact deadline remained.
Scene 3 at `0x10011cdc0` resolved the saved runner-up and used that Agent's
alias in the bulletin details. The four-hour draw queued scene 4 for
1 April at 15:00:02 in the 30-day calendar.

A replay of the shipped `plot_scene.lua` with the captured macOS visit
order and hour draws matched both roles, the home difficulty, the bulletin
operations and both deadlines. The replay supplies the cohort through
test hosts. The default standalone C++ host uses Linux preorder, and
`campaign-startup-contract` checks its separate tied-score case.

The Linux `Run_Act1Scene3` at `0x0814a050` calls `World::GetPerson` on
the real name stored at plot offset `+0x0c`, then reads the Agent alias at
`+0x260`. Scene 4 at `0x0814c7c0` resolves both saved names in lead and
runner-up order. Scenes 5 and 7 at `0x0814bfd0` and `0x0814bb70` resolve
the lead by the name at `+0x8c`. `PlotGenerator::Save` and `Load`
(`0x08144340` and `0x081446f0`) retain both strings. Revision
`1792877132011:57ded7a6:28`. The macOS counterparts at `0x10011cdc0`,
`0x10011d1a0`, `0x10011d840` and `0x10011e080` use the same lookups with
lead and runner-up fields at `+0x90` and `+0x10`. Revision
`1792887617858:2b0e7620:81`.

The [base scene provider](../content/sessions.md#first-campaign-scene)
captures both names at selection. The startup check exercises the original
Agent actions and aliases when the ID is missing, checks that a conflicting
ID cannot change the alias, and verifies the notice branch when the saved
name cannot be resolved. An older save with only an ID still resolves its
Agent and publishes the bulletin.

#### Parallel campaign scenes

In Linux revision `1792877132011:57ded7a6:28`, `PlotGenerator::Run_Scene`
at `0x081503d0` has 39 distinct named scene callees. Acts 1 through 6
contribute 7, 3, 4, 15, 7 and 3 respectively. Act 1 dispatches scenes
1–5, 7 and 8. `RunPlotSceneEvent::Run` at `0x0816dc00` supplies the
saved act and scene. Act −1 goes to the demo dispatcher. Replies and
objective rules enter through separate callbacks.

The same pairs dispatch in the pinned Linux x86-64 routine
`0x004ea5c0`, the [Windows x86 routine](#stock-creation-and-profile-loading)
`0x004a50d0`, and the macOS routine `0x10011bf30`. The macOS table
enters the inlined victory handler for Act 5 scene 7. On Windows and
macOS, notification types 12 and 13 reach scripts `0x47` and `0x48`
through the notification dispatcher.

`session-clock-contract` passes a retained queue with acts 1–14 and
scenes 1–16 through `selectPlotSceneDispatch` with the shipped pack. It admits
all 39 dispatcher pairs and the two [Directory notifications](session-start-date.md#opening-notifications-and-object-updates)
represented as scenes (12, 1) and (13, 1). All 183 other pairs stay
pending. The check compares deadlines, insertion IDs, pending events
and the position of an equal-date ordinary event, then repeats selection.
`campaign-startup-contract` separately checks selected effects
from the generated first save through the ARC defeat, using controlled
clock jumps and moving ordinary event deadlines past the scenes under test.
`seizure-ending-contract` starts from prepared checkpoints and verifies
the saved terminal state and presentation for ARC defeat, GrandTour
victory, and a release queued before the defeat deadline.

In the pinned Linux program at revision `1792877132011:57ded7a6:3`,
`PlotGenerator::Run_Act5Scene2` `0x0814d700` has branches that allocate and
insert two distinct `RunPlotSceneEvent` entries before returning. Each receives
an independent run date with `UplinkEvent::SetRunDate` `0x0816eff0` and is
inserted through `EventScheduler::ScheduleEvent` `0x08169de0`. That insertion
walks past equal dates and inserts before the first strictly later event.
The second call leaves the first pending.

The [selected scene host](../content/sessions.md#campaign-scene-queue)
supports several deadlines on one candidate. The clock check schedules
synthetic successors at equal dates, verifies saved reopening, and tests
an error after scheduling. The record check covers retained and runnable
queues, including duplicate insertion IDs and older body limits.

<a id="campaign-agent-status"></a>
`Run_Act1Scene5` at `0x0814bfd0` finds a saved Agent and their personal
computer. Its successful branch connects the Agent to a separate mainframe,
appends a log there, then deposits a file and updates the mail page at the
Agent's home before calling `Person::SetStatus(2)` at
`0x08164a20`. The setter stores the raw status at `Person+0x224` and
calls `WorldGenerator::ReplaceAdminCompanies` for a nonzero value. The
scene publishes its news after the status call. This read used the pinned
Linux program at revision `1792877132011:57ded7a6:3`.

Selected scenes can request the status change through the existing
administrator-replacement owner. The shipped scene uses it after the file
and mail rows are staged. The [warning delivery](#campaign-personal-mail)
reads the saved state of the second row.
[Selected scene contract](../content/sessions.md#campaign-agent-status)

#### macOS inquiry administrator handoff

Two windowed macOS runs reopened the inquiry checkpoint and dispatched
scenes 3 through 5. In revision `1792887617858:2b0e7620:33`, the scene calls
the status setter at `0x10011dc73` after installing both outgoing mail
rows. The setter `0x10013c2d0` writes 2 before invoking replacement at
`0x10013ac70`. One company had the lead as its administrator. The run
with untouched company fields replaced that administrator in one draw.

For the multi-company run, the probe set two more administrator fields to
the lead's name immediately before the setter. The array read at
`0x10013ad55` contained 127 companies in tree in-order. Replacement walked
it backward and updated the three exact matches through `0x1000d34e0`.
Each selector draw at `0x10012edab` saw 75 targetable people with status
zero. The lead was already excluded. The results at indices 24, 50 and
64 produced three distinct administrators. The scene then published its
bulletin and drew the hour for scene 7.

A standalone `runPlotScene` replay used the recorded relay and replacement
cohorts, projected onto synthetic people and an insertion order that
reproduced the macOS arrays. The base rule consumed the five route draws,
the three replacement draws and the successor hour in order. It matched
the changed companies, status 2, target log pairs, relay cleanup and
local reset. It also checked the home deposit, both mail rows and the
exact scene 7 deadline. The projection supplies the retail selection
order to the standalone scene's Linux-order owners.

<a id="campaign-computer-logs"></a>
`Run_Act1Scene4` at `0x0814c7c0` checks the saved lead and runner-up,
in that order. At `0x0814c902` it writes Revelation 0.7 (binary32
`0x3f333333`) at `PlotGenerator+0x250` before publishing a bulletin using
both aliases. It then resolves ARC's generated central mainframe name.
When the mainframe is missing, the incompatibility notice comes after the
version write and bulletin and before any draw. The successful branch appends
three deletion log entries in order. Each calls
`WorldGenerator::GetRandomLocation` at `0x08154e50`
for its source and stores a single-space owner. That selector draws one
index from the location-name tree's key array. After all three logs the
scene draws an hour below 12 and schedules scene 5 for seven days plus that
hour. This branch order was checked in revision `1792877132011:57ded7a6:8`.

A read-only replay of the pinned Linux x86 game entered scene 4 through
`RunPlotSceneEvent::Run` at `0x0816dc00`. With either Agent absent, the
scene returned after requesting a compatibility notice and kept Revelation
0.2. With both Agents present, the bulletin adapter observed Revelation 0.7
before the mainframe lookup. An absent mainframe kept that version and
returned without a draw, log write or successor. With the mainframe present,
the probe stopped at the first location draw. The harness supplied synthetic
lookups and captured publication calls. The [registered replay](session-start-date.md#independent-linux-inquiry-response-at-seed-123456)
covers the successful scene through all four draws and standalone reopen.

`Run_Act1Scene5`
at `0x0814bfd0` appends one entry to the mainframe after the Agent's
connection, with raw `unknown` source and owner. It resolves the Agent's
personal computer afterward.

Both scenes use the current world date and set Data1 only.
`AccessLog::SetProperties` at `0x0811aef0` stores type 1 and suspicious
flag zero. `LogBank::AddLog` at `0x0811b7b0` takes index -1, uses the
visible array extent, and copies an original at the same index. The read
used the pinned Linux program at revision `1792877132011:57ded7a6:3`.
The default scene 4 stages the bulletin and version in one candidate, then
uses the saved location index and shared paired log bank. Its bulletin and
log text use original content. The startup check dispatches scene 4 after
reopening. It checks the version on both missing-role branches and across
reopen with and without the log bank. It also checks the order of the four
draws, three paired entries and the saved scene 5 deadline.
[Selected log hosts](../content/sessions.md#campaign-computer-logs)

##### Inquiry bulletin and housekeeping at the same deadline

On macOS, a Ghidra replay of the pinned GOG Linux x86 game reproduced the
seed-123456 inquiry through draw 90,643. It gave Act 1 scene 4 and the type-8
housekeeping notification the scene's saved deadline of 21:00:02 on 1 April
2010. The fixture put an aged story at the head of Uplink's news list and
one expired and one unexpired log pair on the ARC mainframe. Both callbacks
held at equality and ran in insertion order one second later.

Housekeeping first kept the aged story at index zero. The scene then
prepended its bulletin, leaving both stories. Scene first moved the aged
story to index one, where the compiled housekeeping loop expired it. Both
orders kept the unexpired pair and the scene's three new pairs in the same
order, used four draws and queued both successors. The native replay staged
the queue and supplied the story-list storage through its adapter.

The standalone `inquiry-tie` case reopens each queue order before dispatch
and reopens the resulting news, paired logs and successors after it.
[Housekeeping age rules](#type-8-log-and-news-housekeeping)

<a id="campaign-agent-actions"></a>
In the pinned Linux program at revision `1792877132011:57ded7a6:3`,
`Run_Act1Scene5` at `0x0814bfd0` resolves a saved Agent and a mainframe.
After their existence checks, it passes the mainframe address to
`Agent::EstablishConnection` at `0x080ffab0`. That is the same routine
used for [NPC mission route evidence](npc-trace-publication.md#file-attempts-and-establishconnection),
including the final reset to the Agent's local host. The scene then appends
a separate access log to the mainframe and resolves the Agent's home.
Revision `1792877132011:57ded7a6:8` confirms that this Agent is the saved
lead at plot `+0x8c` and that the mainframe belongs to ARC. Missing home
takes the notice branch after the connection and mainframe log.

`Data::SetDetails` at `0x08111960` sets type 1, size 3, encryption 5,
compression 0, binary32 version 0.7 and software type 0. The size field
at +0x48 is also the slot count used by `DataBank::PutData` at
`0x081124a0`. The scene grows the personal bank by five memory units with
`DataBank::SetSize` at `0x08112480`, then calls the first-fit overload of
`DataBank::PutData` at `0x08112540`. In Linux revision
`1792877132011:0c9fe5fc:3`, the call at `0x0814c24b` drops the return
value and immediately prepares the lookup of mail screen 3. The scene
installs both mail rows, sets the lead's status to 2, publishes a bulletin
with the lead's alias and schedules Act 1 scene 7 for five days plus one
hour draw below 12.

The default `world.plot-scene` uses `try_deposit_agent_file` to preserve
the bank growth and continue on placement failure. The startup check
fills the standalone file table to its 256-entry limit. It verifies the
growth, route logs, pending mail, status, bulletin and unchanged successor
deadline across a save round trip. The table limit is a standalone
fixture for the ignored result at the native call site.
Retail names the deposit `RevelationCoreV0.7` in Linux revision
`1792877132011:57ded7a6:28`. The base pack names it `r7-manifest.dat`.
An unavailable personal computer or file bank produces the compatibility
notice after the route and copy logs. The startup check exercises this branch
and the successful dispatch after reopening scene 4's save.
[Selected Agent action hosts](../content/sessions.md#campaign-agent-actions)

##### Investigator selection at the inquiry loss deadline

On macOS, a Ghidra replay of the pinned GOG Linux x86 game reproduced the
[seed-123456 inquiry response](session-start-date.md#independent-linux-inquiry-response-at-seed-123456)
through draw 94,590. It kept two eligible characters, emptied the mission
board and queued Act 1 scene 5 and notification type 6 at the scene's saved
deadline of 01:00:03 on 9 April 2010. The native scheduler at `0x08169ce0`
held both callbacks at equality and dispatched them in insertion order one
second later. Both orders used raw zero for the investigator selection at
`0x08156c1f`.

When the notification ran first, it saw lead James Smyth at status 0 and
selected him from two candidates. The scene then changed his status to 2.
When the scene ran first, it changed his status to 2 before the notification
built its pool, and the notification selected Tim Clegg from a pool of one.
Each dispatch used eight draws across the two callbacks and queued both
successors. The native replay staged the queue in memory.

The same replay also kept Smyth as the sole eligible investigator and left a
rank-zero person eligible for company administrator replacement. Dispatch
first selected Smyth with one draw at bound 1 and produced no new Agent.
Scene first set Smyth's status to 2. The dispatch then reached the empty-pool
branch in `GetRandomAgent` and called `GenerateAgent` at `0x08156780`, with
return address `0x08156bfa` and no selection draw. The factory returned Dan
Hornik as the investigator. Both orders held at equality and ended with
Smyth at status 2 and both successor events queued.

The standalone `inquiry-tie` case in `campaign-startup-contract` reopens each
order with each pool size before dispatch. It places an ordinary priority
offer on the board so the choice is visible in the investigator's
assignments. It checks the strict deadline and reopens the lead's status,
the assignment and the new Agent when the pool was empty. Both callback
orders queue exactly one dispatch successor eight hours after its original
deadline and one scene 7 successor five days plus a whole-hour draw from
the dispatch time. The check verifies both deadlines after reopening.

#### macOS ARC mainframe and home handoff

The [windowed retail inquiry checkpoint](#macos-inquiry-handoff) was loaded
again and advanced through scenes 3–5. The debugger moved the clock to one
second after each saved deadline before native scheduler dispatch.

Scene 4 at `0x10011d1a0` published the bulletin and drew three source
locations with bound 405. The macOS key converter `0x10013b010` visits the
left branch, node and right branch. The Linux converter `0x081629e0`
visits the node before its branches, as used by the standalone location
host. In the macOS trace, each draw preceded a deletion log with a
single-space owner. The three calls to `0x1000ea880` wrote matching visible
and original entries at successive indices. A nine-hour draw after the
logs scheduled scene 5 for 8 April at 23:00:03.

Scene 5 at `0x10011d840` called the Agent route routine `0x1000d1b70` with
the saved lead and ARC mainframe. After that call it wrote a separate
paired copy log with `unknown` as source and owner. The home bank grew
from zero to five units and accepted the type-1 file at size three,
encryption five and version 0.7. The handler installed both mail rows and
their View and Cancel controls, set status 2 and published the bulletin.
An eight-hour draw scheduled scene 7 for 14 April at 07:00:04. A native
save and reload retained the status, file metadata, bank size and exact
scene 7 deadline. Disassembly of the same macOS 1.6.9 text section shows
the placement call at `0x10011d9d4` followed by the mail screen lookup at
`0x10011d9e1`, with no branch on the returned value.

The shipped Lua rules reproduced the ordered scene operations and deadlines
when test hosts supplied the captured sources and draws. Standalone uses
its authored catalog text. The replay checked the route and status calls at
the host boundary.

##### Lead Agent’s connection and log cleanup

Three more windowed runs used the same inquiry checkpoint. In the macOS
program at revision `1792887617858:2b0e7620:3`, the probe read the rank and
target at `0x1000d1b70` and the finished route at `0x1000d1c4d`. It took
the pool from the final run by reading 83 relay name keys at `0x10013a3d7`
and resolving them through the computer tree used at `0x10014b850`. The
sampled addresses at `0x1000d1bda` agreed with the indexed entries from
that pool in all three runs.

In two runs the rank-13 lead used two relays and selected the first relay
for cleanup. The four bounds were 4, 83, 83 and 1. The route wrote five
paired entries in order: local connect, two bounces, target connect and
target disconnect. At the selected relay, the visible bounce slot took
the existing bounce from a different source, kept the new timestamp and
cleared suspicion. The original stayed intact. The target connect pair had
suspicion 1 and the disconnect pair had suspicion 0. At `0x1000d250c`,
the route held only the lead's local address. Scene 5 then wrote its
separate copy log.

A standalone probe ran `prepareNpcConnection` for both captures using
the recorded bounds, results and cleanup slots. It matched both routes,
all ten appends, the visible and original entries, and both resets. It
used synthetic computer names to reproduce the recorded pool order and
compared owner classes and payload presence using synthetic text.

The third run reached the fallback at `0x1000d212c` after choosing a relay
whose bank held only the lead's bounce. A fourth windowed run reached it
with three relays and selected the second. The probe read all 404 location
keys before the draw at `0x100139ad0` and verified the selected address on
return at `0x1000d2131`. The visible bounce became a type-1 entry with a
single-space owner, one payload field and suspicion 0. It kept the bounce
timestamp. The original bounce stayed intact.

The macOS converter `0x10013b010` visits the left branch, node and right
branch. The Linux x86 route routine `0x080ffab0` calls `GetRandomLocation`
at `0x08154e50`, whose converter `0x081629e0` visits the node before its
branches. Standalone uses that Linux order. On the fourth run's captured
tree, index 105 selected `145.403.94.223` in macOS order and
`14.754.486.577` in Linux order. Ghidra revisions
`1792887617858:2b0e7620:31` and `1792877132011:57ded7a6:28`.

The standalone fallback replay supplied the six bounded results and used
a synthetic host insertion order to put the macOS address at index 105.
It matched the route, all six log appends, the edited visible entry, the
preserved original and the final reset. This checks cleanup after source
selection with the captured relay pool and a projected location pool.

<a id="campaign-personal-mail"></a>
In the pinned Linux program at revision `1792877132011:57ded7a6:3`,
`Run_Act1Scene5` at `0x0814bfd0` installs two pending outgoing messages on
the Agent's personal computer. The two View callbacks, `Script62` at
`0x0805ca90` and `Script63` at `0x0805ca10`, change the displayed caption
through `EclRegisterCaptionChange`. The Cancel callbacks remove the three
controls for the corresponding row. `Script60` at `0x0805e5b0` removes
its row. `Script61` at `0x0805e680` also calls
`PlotGenerator::PlayerCancelsMail` at `0x08143ee0`, which sets byte
`PlotGenerator+0x18d` to one.

Standalone stores cancellation by scene-authored row ID. Selected scenes
read the ID that matters for their own rules. C++ owns the authenticated
list, message viewer and checked cancellation.

`Run_Act1Scene7` at `0x0814bb70` reads the flag at
`PlotGenerator+0x18d`. A nonzero flag skips delivery. Otherwise the scene
checks the saved Agent and target mainframe, generates an access code and
sends a message with the mainframe link and code through `Message::Send`
at `0x08163620`. The overload of `Computer::GenerateAccessCode` at
`0x08109bd0` formats the saved lead's alias as the name and the lead's
previously assigned personal password as the code. The grant is keyed to
the ARC mainframe. Delivery precedes the home lookup that removes the
three controls for the second outgoing row. Both the cancelled and
successful paths schedule Act 1 scene 8 at the world date plus
`2 + RandomNumber(12)` hours. A failed native compatibility check exits
before scheduling, including when the home lookup fails after delivery.
These branches were checked in Linux revision `1792877132011:57ded7a6:8`.
The shipped scene reads the saved cancellation from row 2, identified by
its raw recipient and ID before resolving the lead. It uses original warning
text and the same original password as the opening home challenge. Its
notice path publishes the sent marker, grants and successor on one candidate.
The startup check opens the generated lead's home with its fixture password,
cancels row 2 through the Mail Settings session command and reopens the save.
Separate branches check grant publication and the pre- and post-delivery
failures.

In the same revision, `Run_Act1Scene8` at `0x08149e50` checks that same
cancellation byte. Zero publishes a type-0 news story through
`CompanyUplink::CreateNews` at `0x08103730`, which stamps the world date
and prepends it. Both branches schedule Act 2
scene 1 at the current date plus three days and one `RandomNumber(12)` hour.
Standalone uses an original bulletin and reads the same stored row as
scene 7. The reopened cancellation suppresses the warning and access grants
in scene 7 and the bulletin in scene 8. With the manifest absent from gateway
memory, the check follows the saved deadlines through the home closure and
ARC's alternate reply. Separate comparisons check the single hour draw.
[Standalone queue contract](../content/sessions.md#personal-computer-mail)

##### Inquiry warning compatibility branches

A headless execution of the pinned `/Linux/uplink.bin.x86` scheduled
Act 1 scene 7 through `EventScheduler::ScheduleEvent` at `0x08169de0`.
`EventScheduler::UpdateProcessEvents` at `0x08169b70` kept each event
queued at equality and dispatched it one second later through
`RunPlotSceneEvent::Run` at `0x0816dc00`.

With the lead and ARC mainframe present and the lead's home Computer
absent, the Player kept the warning, the attached link and lead-derived
code, and the corresponding remembered grants. It then received the
compatibility notice from `PlotGenerator::MessageIncompatibleSaveGame` at
`0x08144f10`. A missing lead or mainframe sent only the compatibility
notice. None of these three branches drew another random value or left
a successor event.

A present home with an empty Mail Settings dialog delivered the warning
and queued scene 8. Cancellation set through `PlayerCancelsMail` skipped
delivery and queued the same scene even without the lead or mainframe.
Both consumed one raw draw of `0x40000000`, which the native scaler
converted to six hours before the two-hour offset. `World::Save` and `World::Load` retained the phase,
mail order, remembered grants and successor queue for all five fixtures
in fresh emulators. These fixtures use synthetic actors and locations
and cover scheduler, mail and save behavior.

#### Repeated inquiry loss

Linux `Run_Act1Scene5` at `0x0814bfd0` appends the eight Mail Settings
widgets with `DialogScreen::AddWidget`. The macOS scene at `0x10011d840`
does the same through `0x1000dbd90` and `0x1000dc0a0`. The Linux widget
remover `0x0810dc60` and macOS `0x1000dc310` stop after the first matching
name. Linux revision `1792877132011:57ded7a6:28` and macOS revision
`1792887617858:2b0e7620:81`.

A windowed macOS 1.6.9 probe reopened the scene 5 save and scheduled a
second dispatch. The later scene grew the bank by five units, deposited
another manifest, appended a second copy of every mail widget and queued
its own warning. Both deposits, widget sets and deadlines survived reload.
Each warning sent one notice and removed one set of warning controls.
On a second branch the probe used the Cancel callback's remover and flag
setter to remove one set before delivery. Both scheduled sends were
suppressed and the other set remained saved. The retail window measured
923 × 717 on a 1792 × 1120 display.

The base scene uses `queue_repeatable_personal_mail` for both row IDs.
Standalone retains the pending counts and cancellation history in the same row.

In Linux revision `1792877132011:57ded7a6:28`, `DialogScreenInterface::Create`
at `0x08097a80` registers the saved widget list when the page opens.
`EclRegisterButton` at `0x08179710` keeps one registration per generated
button name. Cancel scripts 60 and 61 at `0x0805e5b0` and `0x0805e680`
remove the three named widgets for their row through
`DialogScreen::RemoveWidget` at `0x0810dc60`. It deletes the first saved
match and, for the active dialog, removes the registered buttons through
`DialogScreenInterface::RemoveWidget` at `0x08097810`. The active row
disappears. Opening the dialog again registers any saved duplicate.

After sending the warning, Linux scene 7 at `0x0814bb70` and macOS
`0x10011e080` remove the warning's three controls through the same widget
remover used by Cancel. The macOS remover is at `0x1000dc310`, revision
`1792887617858:2b0e7620:81`. An open Mail Settings dialog loses its
displayed row, and reopening registers any saved duplicate.

Linux `DialogScreen::AddWidget` at `0x0810dd50` and `0x0810de50` adds the
widget to the saved list. `DialogScreenInterface` inherits the no-op
`RemoteInterfaceScreen::Update` at `0x080af2c0`. Its active registrations
therefore stay as they were when `Create` ran, except when a widget is removed.
A windowed macOS 1.6.9 debugger probe called scene 5 with an empty Mail
Settings dialog open. All six row controls entered the saved list. The open
dialog registered zero after eight main-loop frames and all six on reopening.
The 1024 × 796 window ran on a 1792 × 1120 display.

The standalone `Desktop` and `PublicServicePage` capture pending row IDs on
entry and carry them through View and Back. Cancel and scheduled delivery
retire a row from that list. Delivery publishes the message, grants and
control retirement together. Reentering the topic reads the pending rows
again, including any added during the visit.

#### Warning delivery after lead replacement

macOS `Run_Act1Scene2` at `0x10011c200` can replace the lead stored at
`+0x90`. It leaves the cancellation byte at `+0x191` intact.
Scene 7 at `0x10011e080` checks that byte before looking up the saved role.
It builds the sender and ARC access code from the current Agent's alias,
sends the warning, then looks up the current home and removes its first
`email2`, `view2` and `cancel2` controls. Linux scene 7 at `0x0814bb70`
uses the same order with the cancellation byte at `+0x18d` and the role
at `+0x8c`. Revisions `1792877132011:57ded7a6:28` (Linux) and
`1792887617858:2b0e7620:81` (macOS).

The windowed macOS 1.6.9 probe reopened a save after scene 5 and invoked
scenes 2 and 5 through the dispatcher. The new lead had a different home.
On reopening, both scheduled warnings sent with the new lead's alias and
ARC access code. The new home lost its controls at the first delivery. The
former home's controls survived both deliveries and a second reload. A
second branch used Cancel's remover and flag setter at the former home
before replacing the lead. Both warnings were suppressed and the new home's
controls survived reopening. The probe measured a 923 × 717 window on a
1792 × 1120 display.

[Standalone mail contract](../content/sessions.md#personal-computer-mail)

#### macOS warning delivery and cancellation

Two windowed macOS 1.6.9 probes started from the
[saved scene 5 checkpoint](#macos-arc-mainframe-and-home-handoff).
For the cancelled fixture, the debugger used the widget remover and the
flag setter `0x100122a10` called by the native Cancel callback
`0x100016260`. A fresh native load retained the flag at plot offset
`+0x191`, the removed warning row and the intact first row. Each probe
advanced the clock to one second after the saved deadlines.

Scene 7 at `0x10011e080` on the uncancelled branch built a code, added it
with the ARC mainframe link, sent the message, then removed the warning
row's three controls. Scene 8 at `0x10011e640` published the bulletin.
The cancelled branch skipped both publications. Both branches queued
scene 8 after two hours plus the drawn hours, then Act 2 scene 1 after
three days plus a new draw.

Act 2 scene 1 at `0x10011e960` replaced the lead's home under the same
name and address in both branches. The replacement was non-targetable
type 16 with trace speed 0, trace action 1, an empty file bank and a
single notice page. Both probes set Revelation to 1.0 and queued
Act 2 scene 2 after seven days and an hour draw. With the research file
absent from gateway memory and ARC unvisited, only the cancelled branch
sent an ARC notice.

A replay of the shipped `plot_scene.lua` with captured scene dates and
hour draws matched the publication gates, closure operations and all six
successor dates. The replay exercised the Lua rules through test hosts.

In the pinned Linux build, `PlotGenerator::Save` `0x08144340` writes
both names with `SaveDynamicString` using a size of `0x80`.
`PlotGenerator::Load` `0x081446f0` restores both fields. `Run_Act1Scene3`
`0x0814a050` passes the saved runner-up name at `+0x0c` to
`World::GetPerson`. In revision `1792877132011:57ded7a6:8`, missing
name or person takes the incompatible-save notice branch before any news
or RNG draw. A successful lookup uses the runner-up's alias at Agent
`+0x260` in one news item's details. It sets scene 4 for the current
date plus two days and one `RandomNumber(12)` hour draw. The standalone
opening captures that role by Person ID. Scene 3 now publishes an original
bulletin with that alias and saves the scene 4 deadline. The startup check
also covers the missing role, exact hour draw and restored bulletin.

##### Tied inquiry warning deadlines

Linux `Run_Act1Scene7` `0x0814bb70` checks the saved cancellation byte
before sending. Removing an absent control returns normally from
`DialogScreen::RemoveWidget` `0x0810dc60`. The macOS counterparts at
`0x10011e080` and `0x1000dc310` follow the same order. Revisions
`1792877132011:57ded7a6:28` and `1792887617858:2b0e7620:81`.

In a windowed macOS 1.6.9 probe, the debugger staged two earlier scene 7
events at the same time and reopened the private scene 5 checkpoint.
At the exact deadline both entries stayed queued. One second later the
uncancelled branch delivered two warnings with the same sender, ARC
link and access code. It removed the three warning controls while
keeping the other outbox row. The cancelled branch delivered zero
warnings. Both branches retained the original later warning event and
added two scene 8 successors. Their hour offsets from dispatch were
10 and 11 in the uncancelled branch and 4 and 11 in the cancelled branch.
Reload retained the flag, controls, warnings and successor dates.

The base scene now delivers directly on a repeated sent row. The
campaign startup check replays the scene after reopening with that
status. It verifies the second warning, the unchanged outbox and known
grants, the independent hour draw and both deadlines through decoding.

##### Warning cancellation after home closure

Linux `PlotGenerator::PlayerCancelsMail` at `0x08143ee0` sets the
cancellation byte at `+0x18d`. `Save` and `Load` at `0x08144340` and
`0x081446f0` persist the byte independently of the outgoing mail controls.
`Run_Act1Scene7` and `Run_Act1Scene8` at `0x0814bb70` and `0x08149e50`
check it before delivery or publication. On macOS the setter is
`0x100122a10`, the byte is at `+0x191`, and the scene handlers are at
`0x10011e080` and `0x10011e640`. The home replacement in Act 2 scene 1
at `0x10011e960` leaves that byte set. Revisions
`1792877132011:57ded7a6:28` and `1792887617858:2b0e7620:81`.

A windowed macOS 1.6.9 probe continued the cancelled branch of the tied
warning case. The two early scene 8 events advanced the campaign to a
home closure while the original scene 7 remained queued. The home had
type 16 and no Mail Settings after closure. Reopening preserved the
cancellation byte. The original deadline remained queued at equality and
then dispatched without mail. The newly queued scene 8 ran after another
reopen and produced no bulletin. The sampled successors were 12 hours
after scene 7 and three days plus 5 hours after scene 8.

The standalone base scene saves the cancellation in pack-owned state
when it retires the outbox. The campaign startup check covers the
cancelled and manifest recruitment branches and dispatches both late
scenes against the reopened closed home.

### Maiden Flight contact

In Linux revision `1792877132011:57ded7a6:15`,
`PlotGenerator::PlayerContactsARC` at `0x08151e90` checks for act 2 and scene 1.
It sends ARC's welcome with `Data::SetDetails(2, 3, 0, 0, 1.0, 10)` on the
Revelation attachment, credits 10,000 through `Person::ChangeBalance`, then
calls `GenerateMission_MaidenFlight` at `0x08146780`. The factory looks up the
Arunmor Internal Services computer by name. It creates a type-0 mission for
objective 5 with ARC as employer and contact, difficulty 6 and both payment
fields set to 10,000. It supplies no link or code. Success gives the mission
to the Player, sets phase `(2, 2)` and schedules `(2, 3)` using `AdvanceMinute(2)`.
The two failed target assertions at `0x08146780` and `0x08151e90` each send a
compatibility message through `0x08145050`. The welcome and credit precede
both failures. Revision `1792877132011:57ded7a6:28` confirms that the failed
assertion in `PlayerContactsARC` reaches its zero return. `Person::Update`
`0x08163a20` then checks ordinary claims for the same submission. The campaign
startup check verifies a matching ordinary deletion claim pays after the
welcome and two compatibility notices.

A headless Linux x86 replay starts in Act 2 scene 1 and enters
`Person::Update` with an ordinary claim in the reply to ARC. The fixture
controls name lookups and records mail and credit calls. The
compiled recipient, mission factory and scheduler run for both
Arunmor target states.

With the named service present, ARC sends the Revelation 1.0
attachment and credits the 10,000 advance. It gives the Player the
difficulty-6 objective 5 assignment with a 10,000-credit payment
and ceiling. The ordinary assignment stays open. The phase advances
to (2, 2), and scene (2, 3) is due two minutes later. The existing
(2, 2) deadline stays queued.

With the named service missing, the welcome retains the same attachment
and advance. The two compatibility notices precede the ordinary claim's
125-credit settlement. The phase stays at (2, 1) and the scheduler
retains the earlier scene alone. Both runs leave the second mail
queued, retain the neutral faction and use zero random draws.

The [Player delivery handler](#campaign-notice-attachments) queues the
welcome before trying to copy its attachment into the gateway. A failed copy
leaves the welcome in the inbox and the reply proceeds.

<a id="maiden-flight-welcome-with-limited-gateway-memory"></a>
A staged GOG Linux x86 replay entered the compiled Act 2 scene 1 contact
with a full gateway, with three free one-unit runs, and with one contiguous
three-unit run. `Player::GiveMessage` at `0x081661d0` appended the welcome
with its own Revelation 1.0 attachment before handing a separate copy to
`DataBank::PutData` at `0x08112540`. The first two layouts kept the
existing bank unchanged. In the third, the program occupied slots 6–8.
All three calls requested the 10,000-credit advance, issued the objective 5
assignment and queued the counteroffer two minutes after the contact. The
previously queued Arunmor launch stayed in place. The calls consumed zero draws.

A fresh emulator loaded the payloads written by the game's message, file bank,
mission, plot and scheduler serializers. Reload preserved the dated welcome,
gateway layout, assignment, Act 2 scene 2 and both deadlines. The original
message serializer stored the envelope without the attachment. The fixture
supplied the date, bank layouts and world lookups and captured the credit request.

Standalone's `campaign-startup-contract` checks an ordinary delivery with
room and a second contact with a full gateway. It reopens the welcome, bank,
credit, assignment and counteroffer deadline. Standalone stores the mail's
attachment value in its own save format.

`Run_Act2Scene3` at `0x081463c0` addresses the Player by name and sends an
Arunmor counteroffer for 15,000 credits in exchange for the ARC attachment.
It schedules no successor. The [standalone reply and scene](../content/mail.md#maiden-flight-contact-and-counteroffer)
use the same effects and timing with original English text.

`PlayerContactsARUNMOR` at `0x08151950` in the same revision accepts the
executable during `(2, 3)`. It stores the version in Faith, credits 15,000,
adds 10 to Uplink and Neuromancer scores in that order, and sends its reply.
It sets bit 0 in the completion mask and the signed faction to +1, then sets
phase `(2, 4)` and schedules `(3, 1)` after `RandomNumber(12)` hours. The
pending ARC assignment survives. In Act 2 the callback returns zero for
both accepted and unmatched mail. `Person::Update` at `0x08163a20` then
checks ordinary claims before removing the message. `plot-reply-v16` preserves
that ordering. The startup check covers missing and mismatched attachments,
the copied binary32 version, the one-draw deadline, the saved payment and
faction, and replay after reopening. The incoming-mail check verifies that a
replacement reply can publish its own credit, scores and completed objective
while continuing through ordinary mail handling.

`PlayerContactsARC` consumes replies in `(2, 2)` and `(2, 3)` after calling
`IsMissionComplete_MaidenFlight` at `0x0814f860`. It never inspects their
body or attachment. The completion routine looks up the named target and
reports a missing computer through `0x08145050`. It continues only when
the infection float at `Computer+0xb8` is strictly positive.
`PlayerCompletesSpecialMission` at `0x0814e6d0` pays the first matching
assignment, adds its difficulty to Uplink, removes the assignment, records
bit 5 and subtracts the difficulty from Neuromancer for the ARC contact.
The caller acknowledges the operation whether or not an assignment paid.
It sets faction -1, phase `(2, 4)`, Revelation 1.0 and Faith 0.1, and inserts
`(3, 1)` after `RandomNumber(6) + 2` hours. It leaves prior events queued.
The startup check reopens a separate ARC campaign branch with the issued
mail attachment in gateway memory. The fixture supplies Arunmor credentials,
Connection Analysis and Firewall Bypass. File Copier uploads the attachment
through the public relay, and Console RUN shuts down the target and disconnects.
After reopening the infected save, the check claims payment through mail and
reopens the settled result with both earlier deadlines still queued.

In `(2, 4)`, `PlayerContactsARC` returns zero and `Person::Update` scans
ordinary claims. The incoming-mail check reopens the same payable deletion
claim in all three scenes with the infection float at zero. Scenes 2 and 3
consume the claim silently and retain the ordinary assignment. Scene 4 pays
and removes it. The check verifies the later inbox entry and saved campaign
schedule in each case.

#### Repeated Maiden Flight recruitment and settlement

The Act 2 scene 1 branch at Linux `0x08151e90` issues Maiden Flight
whenever the named target exists. `Agent::GiveMission` at `0x08101cf0`
appends the new assignment. `PlayerCompletesSpecialMission` at
`0x0814e6d0` pays and removes the first matching description, then records
the objective bit. Its scan also runs when that bit is already set.
On macOS the corresponding entry points are `0x1001233e0`,
`0x1000ce960` and `0x100122a20`. Revisions
`1792877132011:57ded7a6:28` and `1792887617858:2b0e7620:81`.

A windowed macOS 1.6.9 probe replied to ARC after each of two scheduled
[inquiry home closures](#repeated-inquiry-home-closure). The second
contact appended another objective 5 with the same terms. Each contact
granted its own welcome, Revelation attachment, donation and two-minute
counteroffer. Both launch deadlines and both assignments survived reopening.
The probe staged a positive infection at Arunmor. The first claim removed
the earlier assignment. After a reload, the second counteroffer returned
the campaign to scene 3 while objective 5 was already complete. The next
claim paid for the remaining assignment. Both claims credited 10,000,
changed Uplink and Neuromancer by +6 and −6, and kept one objective bit.
The two Act 3 deadlines and empty assignment list survived reopening.

The base `world.plot-reply` rule uses the repeatable assignment hosts for
objective 5. Body 132 keeps distinct IDs in order when Player assignments
share a number. The campaign startup check follows the repeated closure
and both routed claims across record round trips. The second assignment uses
a saved contact with different capitalization. Both replies still go to ARC,
while the assignment's saved contact controls the Neuromancer direction.
The custom contact check pays two different saved rewards in insertion order
for one completed objective. The codec check retains older-body and
duplicate-ID validation.

##### Maiden Flight reply without an assignment

Linux x86 `IsMissionComplete_MaidenFlight` at `0x0814f860` checks for a
positive infection before calling `PlayerCompletesSpecialMission` at
`0x0814e6d0`. The acknowledgement and campaign transition continue
after that call. Ghidra revision `1792877132011:0c9fe5fc:3`.

A windowed macOS 1.6.9 probe staged Act 2 scene 3 on a private copy
of the seed-7 opening save. The Player retained the opening assignment
and had no Maiden Flight assignment or completion bit. The probe queued
three ordinary reports to ARC and reopened the save. `Person::Update`
at `0x10013d690` consumed the first report silently with the offline
target's infection version at zero.

After setting the offline target's version to 1.0 and reopening, the
second report sent one acknowledgement, set faction to ARC and phase to
`(2, 4)`, and set Revelation 1.0 and Faith 0.1. One draw scheduled
`(3, 1)` two to seven hours later. The balance, scores, objective bit,
assignments and earlier deadlines stayed intact. A third report after
another reopen was consumed silently in phase `(2, 4)`. A final reopen
retained the result and the empty recipient queue.

Linux `Person::Update` at `0x08163a20` requires an exact `PLAYER`
sender before checking either the campaign address or ordinary claims.
A second windowed macOS run sent the same body from Arunmor between
the first and second Player reports. With valid infection evidence
saved, the callback consumed the Arunmor report without drawing RNG,
sending mail, changing campaign state or consuming the following
Player report. Reopening retained that Player report at the head.
Its dispatch advanced the campaign once, as in the first run.

`incoming-mail-contract` checks the mixed-sender order across serialized
standalone records with the same absence of an assignment. Both retail
runs staged the phase and target and called the recipient directly.

#### macOS Maiden Flight and the Arunmor counteroffer

A windowed macOS 1.6.9 probe used `/macOS/Uplink` revision
`1792887617858:2b0e7620:3` and reopened the
[Act 2 checkpoint](#macos-warning-delivery-and-cancellation). ARC's contact
at `0x1001233e0` produced the 10,000-credit donation and the 3 Gq Revelation
1.0 attachment. The factory at `0x100123710` issued objective 5 with difficulty 6,
payment and ceiling of 10,000 each, and no links or codes. The counteroffer
deadline was two minutes later. The existing scene 2 deadline stayed queued.

A reply with a clean target was consumed silently. The probe then invoked
the native Revelation launch at `0x100125b70` against Arunmor Internal
Services and observed the target stop with version 1.0. The claim at
`0x1001239f0` removed the assignment, credited 10,000, and changed the Uplink
and Neuromancer scores by +6 and −6. Reload retained both prior deadlines,
the ARC faction, the objective 5 completion bit, Revelation 1.0 and Faith
0.1, and the Act 3 deadline seven hours later in this run.

The other branch reopened the issued assignment and ran scene 3 at
`0x10011f540` just past its saved deadline. Arunmor's contact at
`0x100124ca0` fell through without effects for missing and wrong-title
attachments. It accepted a copy of the issued executable, credited 15,000,
added 10 to both scores, adopted its version for Faith, recorded objective 0,
and set faction +1. The handler returned zero for ordinary mail processing.
After a fresh launch, the Act 3 deadline was still nine hours after the
purchase. The assignment remained active until scene 1 at `0x10011f7c0`
removed it without completing objective 5, sent the ARC warning, published
the type-0 bulletin and queued scene 2 of Act 3.

The probe invoked the launch and reply handlers through the debugger and
kept a native copy of the issued attachment across the branch reload.
The standalone check above covers the File Copier, Console and mail journey.

##### Maiden Flight through the native Console and ARC inbox

A separate windowed macOS 1.6.9 replay staged Act 2 scene 1 and an existing
launch deadline in a private copy of the seed-7 registration save. It sent a
Player message through `Message::Send` at `0x10013b8d0` and dispatched ARC's
inbox through `Person::Update` at `0x10013d690`. The reply issued Maiden
Flight, Revelation 1.0 and the 10,000-credit advance. A second inbox visit
while the target was clean left the assignment and balance intact.

The fixture copied the issued executable into the Arunmor Internal
Services file bank, connected through the public relay and staged one
bypassed device with a trace active. It opened the native Console and
called the RUN continuation directly at `0x10004f130`. The launch added
one attempt, stopped the target, recorded infection version 1.0, emptied
the file bank and returned the Player to the gateway.

A fresh retail process reopened the infected target and the active
assignment. The next ARC inbox visit paid 10,000 credits, changed the raw
scores by +6 Uplink and −6 Neuromancer, and removed Maiden Flight. It
recorded objective 5, advanced to Act 2 scene 4 with ARC alignment,
retained Revelation 1.0, set Faith 0.1, and added an Act 3 deadline six
hours later. The launch and counteroffer deadlines kept their dates.
Another fresh process reopened the same balance, scores, objective,
infection and all three deadlines. A duplicate inbox report left the
balance and deadlines intact.

The standalone `campaign-startup-contract` passed on macOS. Its acceptance
case earns and reopens the objective through File Copier, Console and mail.

##### Arunmor counteroffer after ARC payment

On macOS the scheduler dispatches scene events through `0x100147c30`.
The dispatcher `0x10011bf30` writes the act and scene before calling the
handler. Scene 3 `0x10011f540` sends the same counteroffer with faction
already set to ARC. The Act 2 branch of `0x100124ca0` accepts a Revelation
attachment in this phase regardless of faction. These reads used macOS
revision `1792887617858:2b0e7620:3`. The Linux dispatcher `0x081503d0`,
counteroffer `0x081463c0` and reply at `0x08151950` use the same checks
at revision `1792877132011:57ded7a6:28`.

A windowed macOS run reopened the issued objective, invoked the native
launch and ARC reply, and saved and reopened the settlement. The scheduler
held the counteroffer at equality and dispatched it one second later.
The probe submitted the Revelation 1.0 executable from saved gateway memory
to the native Arunmor reply handler. It credited 15,000 and added 10 to
each score. The objective mask retained bits 0 and 5, the faction became
Arunmor and the queue held both Act 3 scene 1 deadlines. After another
reload, each deadline dispatched and added an independent scene 2 event.

Linux `World::Update` (`0x081702f0`) visits the person tree before the
scheduler. `Person::Update` (`0x08163a20`) processes only the recipient's
head. In phase 2.4 the Arunmor handler declines even a valid attachment.
The ordinary assignment scan still runs, then the head is removed.

A headless Linux x86 replay runs the compiled person tree and scheduler
against an ARC-paid campaign state. The fixture holds the world clock
and supplies one controlled raw draw. It captures outgoing mail and
credit calls. The queue begins with the counteroffer and the existing
Act 3 deadline, and the mailbox holds two Revelation attachments.
The scheduler keeps the counteroffer at exact deadline equality.

On the first admitted sweep, the recipient consumes the first reply
during phase (2, 4) before the scheduler dispatches scene (2, 3).
The counteroffer is the only outgoing mail, no credits are requested,
and the second reply remains queued. On the next admitted sweep,
Arunmor buys that attachment and settles the ordinary deletion claim
in the same message. The purchase requests 15,000 credits and the
ordinary claim requests 101. The combined changes are +10 Uplink and
+15 Neuromancer points. Faith takes version 1.0, the completion
mask holds both bits, and the phase returns to (2, 4) with faction +1.
The supplied draw yields six hours at bound 12. The new Act 3 event is
due at 17:19:05 on 24 March, ahead of the preserved ARC deadline.

`campaign-startup-contract` queues two replies with the executable from
the generated ARC branch at the counteroffer deadline. The following
sweep consumes the first reply in phase 2.4 before sending the invitation.
After reopening in phase 2.3, the remaining reply qualifies for the award
and faction switch. The test retains the earlier ARC settlement and
dispatches both Act 3 deadlines from the reopened standalone save.

##### Competing Act 2 replies in one sweep

In Linux `/Linux/uplink.bin.x86` revision `1792877132011:0c9fe5fc:3`,
`World::Update` (`0x081702f0`) runs the person tree before the scheduler.
`UpdateBTree` (`0x08058860`) visits the array in slot order. Its converter
(`0x08059f00`) writes the node before its left and right subtrees.
`Person::Update` (`0x08163a20`) takes one inbox head and routes by the
message's exact recipient. Each callback reads the current plot phase.

At phase (2, 3), a qualifying report to ARC enters
`PlayerContactsARC` (`0x08151e90`) and settles the positive infection through
`IsMissionComplete_MaidenFlight` (`0x0814f860`). A qualifying attachment to
Arunmor enters `PlayerContactsARUNMOR` (`0x08151950`). Either success sets
phase (2, 4) before the next mailbox can dispatch. The other campaign handler
declines in that phase, so its head goes through the ordinary scan. ARC
settlement removes the Maiden Flight assignment and records objective 5.
The Arunmor purchase records objective 0 and leaves the assignment for expiry.
Each outcome queues one Act 3 scene 1 successor with its own delay.

`campaign-startup-contract` uses the infection earned through the standalone
Console and moves each campaign mailbox to the root of the saved actor tree in
turn. It submits the other reply first, reopens both pending messages, and
checks the strict world-update deadline. It verifies that only the first reply
earns an award, both messages are consumed, and the Maiden Flight assignment
stays active only when Arunmor pays. It also puts Act 2 scene 2 in the same
sweep. `Run_Scene` at `0x081503d0` writes the phase before calling the launch
at `0x0814ded0`. The launch reads the faction set by the winning reply and
skips the launch attempt, Faith reset and extra deadline. The saved phase is `(2, 2)`.
The outcome and single successor survive save and reopen.

A headless Linux x86 replay runs `World::Update` with both recipients
inserted into the native person tree. Each run inserts a different
mailbox first, queues the other reply first, and makes scene (2, 2)
overdue. The fixture supplies the infected target, fixes the clock and
raw draw, and captures outgoing mail and credit calls.

ARC first requests 10,000 credits, changes the scores by +6 Uplink and
−6 Neuromancer, records objective 5 and removes Maiden Flight. Arunmor
first requests 15,000 credits, adds 10 to both scores, records objective
0 and leaves Maiden Flight active. Both runs consume both inbox heads.
The due launch sees the chosen faction, preserves the infection and
Faith version, and leaves phase (2, 2). Each run uses one draw and
queues one Act 3 scene 1 event. The supplied draw gives a five-hour
delay for ARC and a six-hour delay for Arunmor.

<a id="scaled-act-2-and-3-handoffs"></a>
Linux x86 revision `1792877132011:0c9fe5fc:4` confirms the three ways to
schedule Act 3 scene 1. The unaffiliated launch at `0x0814ded0` and the
accepted Arunmor reply at `0x08151950` each call `RandomNumber(12)`.
ARC settlement at `0x0814f860` adds two hours to `RandomNumber(6)`.
The Act 3 handlers at `0x08149be0`, `0x0814b140`, `0x08149980` and
`0x08149760` each use `RandomNumber(12)` for their successor hour. The
bundled providers apply the [Linux scaler](session-start-date.md#bounded-draw-arithmetic-across-builds)
to the portable draws. The checks pin the exact deadlines and RNG cursor
through the replies, launch, reports and Act 4 handoff.

### Act 2 inquiry transition

In Linux revision `1792877132011:57ded7a6:28`, `Run_Act2Scene1` at
`0x0814b4e0` derives the home name from the captured real name at plot
offset `+0x8c` and calls `World::GetComputer`. A missing computer triggers
the compatibility notice. The macOS handler at `0x10011e960` uses the
corresponding name at `+0x90` in revision `1792887617858:2b0e7620:81`.
It replaces the home under the same name and IP
with a non-targetable type-16 computer, trace speed zero, trace action 1,
and a single message screen. It then sets Revelation to `1.0f` and checks
for the copied research file by exact name in the Player's own file bank.
`Computer::Computer` at `0x0810b920` constructs new file, log and record
banks and clears its three recent-hack counters at `+0x04`, `+0x08` and
`+0x0c`. `World::CreateComputer` at `0x08170b00` binds the new computer to
the existing virtual location. `MessageScreen::MessageScreen` at
`0x08110c60` initializes the next page to -1, which the scene leaves in
place. The lookup calls `DataBank::GetData` at `0x08112f40` for
`RevelationCoreV0.7`. The exact `strcmp` compares the file title and
ignores encryption.
With the file present, ARC sends one message. With the file absent, a
cancelled warning calls `World::GetPerson` using the captured real name
to obtain the alias for a different ARC message. A missing Person sends a
compatibility notice and exits before the hour draw, after replacing the
home and setting Revelation. If the warning was uncancelled
and the Player visited ARC, ARC sends a third message. With neither the
file, cancellation nor visit, the scene schedules directly without mail.
Successful branches schedule Act 2 scene 2 at the world date plus seven
days and one `RandomNumber(12)` hour.

`Connection::Connect` at `0x08120520` checks the connection owner and
destination company's raw name after starting the Player security and LAN
monitors. Owner `PLAYER` and company `ARC` call `PlayerVisitsPlotSites`
at `0x08143f10`, which sets byte `+0x18c`. This happens at connection,
before authentication. Plot Save at `0x08144340` writes this byte and
the following cancellation byte separately. Load at `0x081446f0` reads
them in the same order. The [standalone visit rule](../content/sessions.md#campaign-site-visits)
records an admitted Player connection before login. The startup test checks
the default ARC match at the public Andromeda terminal, a refused direct
dial to the private mainframe and a replacement rule that selects Uplink.
The inquiry journey branches after the warning bulletin and dials the public
terminal while the manifest is still at the lead's home. It disconnects,
saves, reopens and dispatches Act 2 scene 1 through the world scheduler.
The visit-only message from `internal@ARC.net`, the closed home and the
scene 2 deadline survive another reopen.
The [shipped Act 2 scene](../content/sessions.md#closing-the-inquiry-home)
uses authored notice and mail text and looks up the base pack's
`r7-manifest.dat`. The startup check authenticates to the lead's home with
the fixture password, copies the deposited file with File Copier and saves
it while encrypted. After reopening, the scene recognizes the copy, sends
the manifest reply and replaces the home. The standalone scene resolves
the captured name independently of the Agent role. The startup check
covers the manifest branch when the Person is unavailable, the cancellation
branch with and without a matching Person, and the fallback for older saves.
It also checks filename matching, mail precedence and the missing home.

The Linux instruction scan for byte operands at `+0x18c` and `+0x18d`
found the visit branch in Act 2 scene 1 and the cancellation branches in
Act 1 scenes 7–8 and Act 2 scene 1. Those are the gameplay reads of the two
bytes identified by the scan. Save and Load also retain them.

#### Repeated inquiry home closure

Linux `Run_Act2Scene1` at `0x0814b4e0` and its macOS counterpart at
`0x10011e960` check that the named home exists before replacing it.
The same existence check admits a personal home or a prior replacement.
Each successful replacement sets Revelation to 1.0, evaluates the recruitment
facts and draws its own hour for Act 2 scene 2. Revisions
`1792877132011:57ded7a6:28` and `1792887617858:2b0e7620:81`.

In windowed macOS 1.6.9, the two early bulletin scenes from the
[cancelled warning case](#warning-cancellation-after-home-closure) queued
two distinct Act 2 scene 1 deadlines. The probe saved and reopened after
the first closure. The second deadline remained queued at equality.
On the next second retail replaced the closed computer at the same name
and address and reset the staged Revelation 2.0 back to 1.0. Both
dispatches sent the cancellation offer. The first scene 2 deadline was
seven days and eight hours after dispatch. The second was seven days
after dispatch. Both offers and deadlines survived reopening.

The standalone closure hosts accept a repeat for the same saved notice
references. The default `world.plot-scene` rule reapplies its existing
cleanup mask and branch selection. The campaign startup check exercises
the repeat after reopening and checks the reset, offer, draw and saved
deadlines. The public-service check uses a replacement provider to
exercise matching and different notices, verify that the home remains
unavailable to personal services and check that the original clear effect
removes its tracked address.

#### Tracker entries after inquiry closure

Linux `Run_Act2Scene1` at `0x0814b4e0` (revision
`1792877132011:0c9fe5fc:4`) and macOS `0x10011e960` (revision
`1792887617858:aebc3458:3`) replace the computer and leave the plot
generator's tracked address list intact. A debugger fixture staged an infected
lead home followed by a second infection in windowed macOS 1.6.9. The
dispatcher installed a clean type-16 notice at the same address. The native
save and a fresh launch restored the clean computer and both address rows
in their original order. Native Faith at `0x100125e00` on the clean notice
preserved both rows.

In a second probe, Faith cleared the other site. A direct native Revelation
call at `0x100125d50` infected the clean notice and appended the address
again. Faith cleared the version and left one of the two adjacent entries.
After another reinfection, the native restart check produced the same result
on the staged offline notice.
Linux `Disinfected` at `0x0814e8a0` and macOS `0x100129eb0` advance the
list index after removal. The macOS shutdown and restart handlers at
`0x1000dadf0` and `0x1000d9f20` use the same removal routine. These calls
establish the state behavior for a staged overlap. The notice's public page
exposes only the closure message.

Linux `RevelationTracker::Tick` at `0x080d9a00` and its macOS counterpart at
`0x10008c580` read the raw list size for the heading and test the current
computer's positive version when formatting a row. The windowed probe opened
the retail Tracker with only the clean address left. After Listening, its
caption showed the infected heading with no address row. The standalone
campaign startup test covers the closure, save and reopen, the clean Faith
draw, reinfection and offline restart. The Software launcher test checks
the same heading with no visible infection rows.

#### macOS inquiry recruitment precedence

A windowed macOS 1.6.9 probe reopened the scene 5 checkpoint for all
eight combinations of gateway copy, warning cancellation and ARC visit.
It called the native cancellation and visit setters at `0x100122a10`
and `0x10012a490`. For the copy cases it used the file copy constructor
`0x1000e1380` and first-fit insertion `0x1000dfe60` to put the encrypted
size-three file from the Agent's home in the gateway bank. A ninth case
changed only the copy's filename case. The probe saved and reloaded each
input before invoking the native scheduler at `0x1001427f0`, one second
after each of the next three scene deadlines. Ghidra revision
`1792887617858:2b0e7620:49`.

Scene 1 of Act 2 sent one ARC notice for the exact encrypted copy in
all four cases. Without it, cancellation took precedence over a visit.
The visit alone sent its own notice. With both flags clear, an absent
copy or a wrong-case filename yielded no ARC notice. Native
reload retained the notice outcome, the closed home and its empty bank,
Revelation 1.0, the gateway copy's metadata and the exact scene 2 deadline.

The standalone `runPlotScene` replay used the corresponding authored
filename and catalog notices. For all nine inputs it matched mail
selection, home closure and the successor time using the captured dates
and the hour offsets recovered from the retail deadlines. The session
codec round-trip retained each result. The probe stages the visit through
the setter, while the standalone startup check above covers a live dial.

`Run_Act2Scene2` at `0x0814ded0` tests faction at `+0x190`. For zero it
finds Arunmor's Internal Services, increments `+0x24c`, and calls
`RunRevelation` at `0x0814d5d0` for version `1.0f`, passing exposure 2.
The overload infects one clean target and publishes one type-6 bulletin
through `NewsRevelationUsed` at `0x08145370`. The exposure argument selects
the partial-defense text. A positive target skips the infection and news
after the caller's counted attempt. The direct call preserves the Player's
route. The scene then sets Faith to `0.2f` and
schedules Act 3 scene 1 at the current date plus one `RandomNumber(12)`
hour. A nonzero faction skips those effects. The [shipped launch](../content/sessions.md#campaign-scene-infection-launches)
uses the selected infection and outbreak rules and the original console
news catalog. The startup check covers aligned and unsigned routes, a
positive target, the publication order, and reopening before and after
dispatch.

In revision `1792877132011:57ded7a6:8`, `PlayerContactsARC` at `0x08151e90`
schedules Act 2 scene 3 two minutes after giving its first assignment.
`Run_Act2Scene3` at `0x081463c0` sends one notice to the Player from
`internal@Arunmor.net`. The unsigned-player launch in scene 2 schedules
Act 3 directly.

`Run_Act3Scene1` at `0x08149be0` first calls `PlayerFailsSpecialMission(5)`
at `0x08146510`. That routine removes a matching Player assignment by
its special mission description. Faction +1 sends an ARC notice before
publishing the corresponding bulletin. The other branch publishes its
own bulletin. Both schedule Act 3 scene 2 at the current date plus one day
and one `RandomNumber(12)` hour. The [standalone scene](../content/sessions.md#scheduled-campaign-expiry)
uses the numeric objective and original bulletin and mail text.

### Act 3 Revelation submissions

Linux revision `1792877132011:57ded7a6:28` resolves the later attachment
handoff in `PlotGenerator::PlayerContactsARUNMOR` at `0x08151950`.
`Company::Update` at `0x08163a20` routes Player mail by the exact recipient
`internal@Arunmor.net` and skips normal mission matching when the handler
returns nonzero. In Act 3 the handler returns 1 for every submission.
An attachment must have type 2 at `+0x44` and the exact title
`Revelation` at `+0x04` before any message or payment is produced.

The faction check at `0x08151bfd` sends faction +1 to a refusal. For
every other faction value, the x87 comparison at `0x08151c11` and `JA` at
`0x08151c18` admit a version at `Data+0x54` strictly greater than Faith
at `PlotGenerator+0x254`. Equal and older versions reach the refusal.
The purchase copies the binary32 value to Faith, credits 25,000 under the
Faith project, changes the Uplink and Neuromancer scores by +10 each in
that order and sends the acknowledgement. Both branches use `Arunmor` as sender.
There are no direct RNG draws, scene scheduling calls or changes to phase,
faction or objective bits in the Act 3 branch. The Act 2 scene 3 branch
still uses the separate counteroffer.

The [bundled reply](../content/mail.md#act-3-revelation-submissions) uses
its authored catalog message bodies and the existing reply host API.
A purchase requires known Faith and faction values in standalone
records. The [incoming-mail fixture](../../tests/incoming_mail.cpp) reopens
saved attachments, uses adjacent binary32 versions, and checks payment,
ratings, refusal and silent consumption through the recipient update.
It checks purchases with an unaligned Player, an ARC ally and a saved
faction of 2. Missing faction and Faith values cannot authorize payment.
The campaign startup check follows the saved Maiden Flight settlement to
Act 3 scene 2. It queues ARC's issued Revelation from gateway memory,
reopens the pending submission and verifies the purchase. Submitting the
same file after reopening the paid save produces the equal-version refusal.
Both replies preserve the scheduled scene 3 deadline.

The macOS 1.6.9 recipient update at `0x10013d690` checks the exact Arunmor
mailbox and calls `0x100124ca0` for Player mail. The Act 2 scene 3
purchase returns zero after updating Faith, crediting 15,000 and
scheduling Act 3 scene 1. Control then reaches the ordinary assignment
scan on the same inbox head. In Act 3 the callback returns one after
the 25,000-credit purchase, a refusal or a silent rejection. The
recipient update skips the ordinary scan and consumes the head.
This matches the Linux return paths. Ghidra macOS revision
`1792887617858:2b0e7620:3`.

A windowed probe reopened the [Act 3 checkpoint](#macos-arunmor-incident-and-services-update)
and staged Faith at 0.5. It called the native reply handler with the
adjacent higher binary32 version and observed purchases for factions
0, -1 and 2. Faction 1 refused that version. Equal and lower versions
were refused, and a missing attachment, a different type or a different
title was consumed silently. The faction 2 purchase retained the exact
new Faith version, payment, both score changes and the scene 3 deadline on
reload. Resubmitting the same version yielded a refusal.

`incoming-mail-contract` queues one valid attachment with a payable
ordinary deletion claim in its body and reopens the pending message.
The Act 2 case checks the purchase acknowledgement, the ordinary
payment and head removal. The Act 3 case checks the purchase and head
removal with the ordinary assignment still active. The fixture exercises
the standalone recipient update with synthetic company and mission state.

##### Last purchase before Act 4

In `/Linux/uplink.bin.x86` revision `1792877132011:0c9fe5fc:3`,
`World::Update` at `0x081702f0` runs the person pass before the scheduler.
`Person::Update` at `0x08163a20` reads and removes only inbox index zero.
`PlayerContactsARUNMOR` at `0x08151950` uses the current act at receipt.
In Act 4 the callback checks mission descriptions in the body and consumes
the message. The attachment purchase is exclusive to the Act 3 branch.
`Run_Scene` at `0x081503d0` writes act and scene before issuing the first
Act 4 offer. This order permits one final purchase when the recipient's
update and the due scene run in the same sweep.

`campaign-startup-contract` opens a branch at the scheduled Tracer offer,
queues two qualifying versions and reopens them at deadline equality.
On the next admitted world sweep, the first version pays once, updates
Faith and both scores, and leaves the second submission pending as the
Tracer offer opens. Reopening in Act 4 retains both the new offer and the
pending attachment. The next sweep consumes it without a reply or an
additional payment. This uses synthetic attachments and standalone save
slots.

A headless Ghidra replay ran the pinned Linux x86 `World::Update`,
recipient callback and scheduler at three held game times. The Tracer
event stayed queued at 09:00:00 on 18 May 2010. The probe then supplied
Revelation 1.0 and 1.25 to the Arunmor inbox with Faith 0.5 and ARC
alignment. At 09:00:03 the recipient processed the first attachment in
Act 3 and stored Faith 1.0. It requested a credit of 25,000, followed by
10 Uplink points and 10 Neuromancer points. The acknowledgement was
dated at dispatch. The scheduler then entered scene 4/1 and published
one Tracer offer. At 09:00:06 the recipient consumed the second
attachment in Act 4 without another credit, score change or notice.
The offer and deadlines stayed in place.

The native probe staged the recipient and attachments in memory, held
the clock, and supplied the Tracer mission record at the constructor
boundary. The compiled scene set the phase, called the constructor,
inserted the offer and queued both successors. Two zero hour samples
put scene 4/7 on 22 May and scene 4/13 on 25 May at 09:00:03. A later
sentinel event stayed queued. The standalone check builds the offer
through the campaign rule and verifies the boundary across save and
reopen. The native replay kept its pending mail live in memory.

#### An older program at the Act 2 and Act 3 handoffs

Linux `PlayerContactsARUNMOR` at `0x08151950` checks the attachment type
and title in both branches. Act 2 scene 3 copies the version to Faith
without a version comparison. Act 3 requires a higher version. Neither
branch checks encryption or compression. Ghidra revision
`1792877132011:0c9fe5fc:3`.

A windowed macOS 1.6.9 probe opened two private copies of the seed-123456
save. Both used Faith 0.5, ARC alignment and the same type-2 submission
at version 0.25, encryption 2 and compression 1. The Act 2 scene 3
recipient update copied 0.25 to Faith, credited 15,000, added 10 to both
scores and recorded objective 0. One draw scheduled Act 3 scene 1.
Act 3 scene 2 refused the older version, left Faith at 0.5 and preserved
the balance, scores, objective bits and queue. Both results survived
save and reopen. The probe staged the phases and dispatched each attachment
in the live inbox before saving the outcome.

The standalone `incoming-mail-contract` reopens this attachment before
dispatch. Its Act 2 case also settles an ordinary claim on the same
message after the purchase. Act 3 consumes the message after the refusal
and leaves the ordinary claim active.

#### Queued Revelation attachments on reload

Linux revision `1792877132011:0c9fe5fc:3` shows that
`Message::Save` (`0x08162cb0`) and `Message::Load` (`0x08162d60`)
serialize the mail record without its owned Data.
[Native message storage](file-banks.md#initial-records-and-consumers)

A windowed macOS 1.6.9 probe branched from a private copy of the
seed-123456 first save. It staged phase 3.2, ARC faction and Faith 0.5.
In both branches it attached a copy of a type-2 Revelation 1.0 record
(`0x10013b820`) and sent two messages through `Message::Send`
(`0x10013b8d0`). The recipient inbox held both records and both
attachments before dispatch.

| Dispatch preparation | First recipient update | Second recipient update |
| --- | --- | --- |
| Same live session | Purchases Revelation for 25,000, adds 10 to both scores and sets Faith to 1.0 | Refuses the equal version without another award |
| Save and reload while both messages are pending | Consumes the first record silently after Data is dropped | Consumes the second record silently after Data is dropped |

The native load retained the queued subjects, date stamps and order.
The recipient update (`0x10013d690`) consumed one head per call in
both branches. Dispatch left the campaign phase and scheduled events
intact. The final reload retained the empty recipient inbox, payment
and Faith version for each branch. The probe used a staged campaign
checkpoint and called the recipient update directly.

Standalone retains queued attachments in its own save format. The
[incoming mail fixture](../../tests/incoming_mail.cpp) reopens both
pending submissions, pays once, reopens with the second attachment
still pending and refuses the duplicate. It checks the remaining
queue row as well as the award and refusal.
[Standalone mail contract](../content/mail.md#act-3-revelation-submissions)

### Act 3 services update

In Linux revision `1792877132011:57ded7a6:8`, `Run_Act3Scene2` at `0x0814b140`
publishes two stories before updating the Uplink Internal Services menu.
It gets screen 1, inserts an option at index 5 with target 3 and access
level 10, then
installs generic screen type `0x19` at slot 3 with a return to screen 1.
The option and subtitle refer to Revelation and Faith. It schedules Act 3
scene 3 two days and one `RandomNumber(12)` hour later.

`RemoteInterface::RunScreen` at `0x080ae120` maps type `0x19` to
`FaithScreenInterface`. Its `Create` at `0x08099680` renders Faith first,
then Revelation, reading both live plot versions and formatting each to one
decimal place. The explanatory text reveals over 2,000 milliseconds.
`CloseClick` at `0x08099c50` returns through the generic screen's next-page
field. Escape at `0x08099cf0` calls the same close path.
The [standalone page](../content/services.md#campaign-program-version-report)
uses original text and layout.

At revision `1792877132011:0c9fe5fc:3`, the Linux scene publishes both stories
before calling `World::GetComputer` at `0x081706a0`. A missing computer or an
absent, null or wrong-type screen 1 reaches a fatal assertion before menu
insertion and before the draw for scene 3. Standalone handles a missing named
service by retaining both stories and sending a compatibility notice. A
failed repeat preserves earlier report rows, menu entries and pending
deadlines. The campaign startup check exercises this through the world
scheduler and reopens the saved outcome.

#### Linux version report service checks

A headless probe dispatched Act 3 scene 2 in the pinned
`/Linux/uplink.bin.x86` one second after its deadline. The exact-deadline
pass left the event queued and the news list empty. Each branch prepended
the same two type-0 stories, with the service story ahead of the research
story. Both used the dispatch date.

A missing Internal Services Computer, an unused slot 1, a valid slot with
a null page and a wrong page type reached distinct diagnostic calls in
`Run_Act3Scene2` at `0x0814b42f`, `0x0814b3ff`, `0x0814b45f` and
`0x0814b27f`, respectively. The probe stopped at each diagnostic before
the fatal write. The earlier Act 3 scene 4 deadline was still queued.
There was no report page, new successor or random draw at that boundary.

With a valid menu, option 5 opened page 3 at access level 10. Page 3
stored type `0x19` and returned to page 1. One raw draw of `0x40000000`
produced six hours, placing scene 3 two days and six hours after dispatch.
Native World reload retained the news, menu entry, page, both program
versions and both deadlines. The probe exercised scheduler and save
behavior with a synthetic computer and menu.

#### macOS Arunmor incident and services update

A windowed macOS 1.6.9 probe loaded the
[Act 2 checkpoint](#macos-warning-delivery-and-cancellation) and set the
clock one second past each saved deadline. Act 2 scene 2 at `0x10011f400`
checked faction zero, incremented the attempt counter from zero to one
and launched against Arunmor Internal Services. The target recorded
Revelation 1.0, stopped and cleared nine files. The handler published
one type-6 bulletin keyed to the target and set Faith to 0.2.

Act 3 scene 1 at `0x10011f7c0` called the expiry routine for objective 5
before its unaligned bulletin. Scene 2 at `0x10011f9f0` published two
type-0 stories before setting menu option 5 to open page 3 at access
level 10. Page 3 stored type `0x19` and return page 1. Native reload
retained the page, both program versions and the exact scene 3 deadline.
The shipped Lua rules matched the ordered operations and all three
successor dates on the captured inputs through test hosts.

Linux `0x0814ded0` and macOS `0x10011f400` both gate the launch on
an exact zero faction. The base rule now skips the effects for any
stored nonzero value. The startup check covers a value beyond the two
named factions and preserves the older record case.

##### Repeated program-version publication

A windowed macOS probe followed the two saved deadlines from the
[counteroffer branch](#macos-maiden-flight-and-the-arunmor-counteroffer)
through both Act 3 scene 1 and both scene 2 dispatches. At each scene 2
deadline the event stayed queued. One second later it published the two
stories and drew its scene 3 successor. Both versions stayed at 1.0.

The first dispatch inserted the report option at index 5. The second
inserted another at index 5 and shifted the first to index 6. Both options
pointed to page 3 at security level 10. Page 3 held one type-25 report
with return page 1 after each native reload. The macOS list insertion
`0x1000de340` increases the menu count. Linux `MenuScreen::AddOption`
`0x08110420` also inserts at the fixed index through `0x08110710`. The
native execution check used macOS revision `1792887617858:2b0e7620:50`.

The standalone replay fed the two captured dates and hour offsets through
`GameSession::prepareWorldUpdate`. It matched all four news publications
and both exact successors through save and reopen. The campaign startup
check exercises a repeated publication on a reopened world and checks
both successors, both menu entries and the shared report after a codec
round trip. The Internal Services check opens both entries in the
authenticated menu and returns to it with the same principal.

##### Act 2 launch and prior recovery

A windowed macOS probe reused the saved Act 2 deadline for eight cases.
Three clean starts with prior attempt counts of 0, 1 and 2 stopped the
target and produced the first, second and later type-6 reports. The
helper at `0x100125fa0` selected the report after the increment. Factions
−1, 1 and 2 advanced the phase with no attempt, Faith change, news or
successor. With a running Revelation 1.5 target, the guard at
`0x100125d94` preserved the version, date and banks. The unaligned scene
still counted an attempt, set Faith to 0.2 and queued Act 3 scene 1.

In the stopped-target case, the probe ran the scheduler at the exact
scene deadline. Scene 2 stayed queued. The earlier security sweep at
`0x100143de0` reached the offline branch in `0x1000d9f20`. It restored
running state, cleared the version and removed the tracked address
without a report. One second later Scene 2 saw a clean target, stopped it
at version 1.0 and published the later report. Native save and reload
retained the final target state, attempt count, Faith, news and deadlines
in all eight cases. Ghidra revision `1792887617858:2b0e7620:50`.

The standalone replay matched the eight outcomes and the exact queued
dates using the hour offsets from retail. It ran the stopped-target case
through both deadlines in `GameSession::prepareWorldUpdate`, with the
captured target state in a synthetic world. That replay observed retail
retaining the date when recovery cleared the version. The current
[standalone save contract](../content/sessions.md#saved-revelation-observations)
retains the date at that boundary. Both record a new date at the next
launch.

##### Paired Act 2 launches

The [reopened repeat-closure save](#repeated-inquiry-home-closure) supplied
two Act 2 scene 2 deadlines seven hours apart. A windowed macOS 1.6.9 run
dispatching through `0x1001427f0` launched against clean Arunmor Internal
Services after the first deadline, published the first report and saved
one Act 3 scene 1 successor. The native security sweep restored the
stopped target before the second deadline. The second launch remained
queued at equality. One second later it stopped the target again, used the
new infection date and published the second report. The first Act 3
successor had already dispatched by then.

In a second branch the probe staged a running Revelation 1.0 target with
the first infection date after recovery. The second launch preserved that
target and the first report. The first Act 3 successor was still queued.
In both branches the second launch raised the attempt total to two, set
Faith back to 0.2 and added its own Act 3 scene 1 deadline. Native reopen
retained the target, reports and remaining successors. The native launch
handlers are Linux `0x0814ded0` and macOS `0x10011f400`, revisions
`1792877132011:57ded7a6:28` and `1792887617858:2b0e7620:81`.

A synthetic standalone world replayed both pairs through
`GameSession::prepareWorldUpdate` with the captured launch deadlines and
each launch's captured hour draw. It matched the exact-date gate,
intervening recovery, bulletin counts and order, infection dates and
successors. The replay retained the earlier successor when it was still
pending and checked both save and reopen boundaries.

### Act 3 findings bulletin

In Linux revision `1792877132011:57ded7a6:8`, `PlotGenerator::Run_Act3Scene3`
at `0x08149980` builds one Arunmor research bulletin. The branch on the plot
faction at `+0x190` adds a paragraph about hired agents when the value is 1.
Otherwise it describes future board work and the 25,000c reward for another
48 hours. Both paths end with Faith's purpose and the start of the federal
investigation. `News::News` at `0x08106a40` initializes type 0. The scene
publishes through `CompanyUplink::CreateNews` at `0x08103730`, then uses
`AdvanceDay(2)` and one `RandomNumber(12)` hour draw for Act 3 scene 4.
The [standalone rule](../content/sessions.md#arunmors-findings) selects original
English article text through the existing scene API.

### Act 3 federal investigation

In Linux revision `1792877132011:57ded7a6:28`, `PlotGenerator::Run_Act3Scene4`
at `0x08149760` builds a type-0 bulletin about the investigation into ARC and
its control by Andromeda. It streams the saved lead's name directly from
plot offset `+0x8c`. `Run_Act1Scene2` at `0x0814cd40` fills that field from
the Person name at `+0x04`, which `Person::SetName` at `0x08164d70` writes.
`PlotGenerator::Save` at `0x08144340` writes the field as a dynamic string.
`PlotGenerator::Load` at `0x081446f0` restores it. Earlier inquiry bulletins in
scenes 3, 4 and 5 read Agent handles at `+0x260` after looking up the Person.

It publishes through `CompanyUplink::CreateNews` at `0x08103730` and schedules
Act 4 scene 1 for the current date plus two days and one `RandomNumber(12)`
hour draw. The [standalone rule](../content/sessions.md#federal-investigation-bulletin)
captures the real name at selection and retains it independently of the
opening lead's Person ID. The startup check follows the inquiry and bulletin,
exercises a retained name without an Agent ID, and checks the fallback for
saves carrying only the ID. A save with neither value receives a general report.
The record check verifies round-trip persistence for the name alone.

#### Linux Act 3 campaign through native reloads

The pinned Linux x86 program `/Linux/uplink.bin.x86` at image base
`0x08048000` (SHA-256 `ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`)
ran all four Act 3 scenes in succession for ARC, Arunmor and an unaligned
Player. A Ghidra emulator fixture supplied a Player with a Gateway, a valid
location, the Uplink services menu and a saved research lead name. It used
the compiled `EventScheduler::Update` at `0x08169ce0` and native
`World::Save` and `World::Load` at `0x08170470` and `0x08170530`.
Each scene stayed queued at equality and ran one second later. The fixture
reopened the full World stream in a fresh emulator after every scene and
used the reloaded queue to reach the next deadline.

| Scene | Native entry point | New reports | Successor | Delay from dispatch |
| --- | --- | ---: | --- | --- |
| 3/1 | `Run_Act3Scene1` at `0x08149be0` | 1 | 3/2 | 1 day + 6 hours |
| 3/2 | `Run_Act3Scene2` at `0x0814b140` | 2 | 3/3 | 2 days + 6 hours |
| 3/3 | `Run_Act3Scene3` at `0x08149980` | 1 | 3/4 | 2 days + 6 hours |
| 3/4 | `Run_Act3Scene4` at `0x08149760` | 1 | 4/1 | 2 days + 6 hours |

Each dispatch used the single supplied raw draw `0x40000000` with bound
12. All 12 reloads retained the exact successor date, faction, completion
bits, program versions, lead name and accumulated news. Scene 1 removed
the outstanding Maiden Flight assignment on the Arunmor and unaligned
fixtures. Scene 2 added menu option 5 with access 10, leading to the type
`0x19` report in slot 3 and back to menu slot 1. Those slots survived
each subsequent reload. Scene 3 used the hired-agents paragraph for Arunmor
and the board-work paragraph for ARC and unaligned. Scene 4 inserted the
saved name for all three factions.

The fixture intercepts outgoing mail at `Message::Send` and advances the
World clock directly. It verifies the compiled scheduler and saved state.
Mailbox delivery and interactive rendering require separate checks.

#### macOS findings and federal investigation

Windowed macOS retail 1.6.9 at revision `1792887617858:2b0e7620:3`
reopened private copies of the [Act 3 scene 2 checkpoint](#macos-arunmor-incident-and-services-update).
The probe staged each faction in turn and set the clock one second past
each retained deadline. The findings scene at `0x10011fc90` used the
hired-agents paragraph for faction 1. Factions 0 and -1 received the
mission-board paragraph and the 48-hour reward window. The federal scene
at `0x10011fff0` inserted the name stored at plot offset `+0x90` for all
three factions, without a Person lookup.

Each callback published one type-0 story through `0x1000d4fd0` before
drawing an hour with bound 12 at `0x10011feae` or `0x1001201d3`.
Each scene added two days and the drawn hour to its dispatch date.
Reload after each callback retained the article, faction, lead name and
exact successor date, and the completed scene had left the queue. The
successors were Act 3 scene 4 and Act 4 scene 1.

A replay of the shipped `plot_scene.lua` used the six captured dispatch
dates and hour draws. It matched the news type, faction branch and
successor deadline, and checked that the federal report requested the
saved opening-lead name. `campaign-startup-contract` separately verifies
that the standalone host supplies the Person name when it differs from
the handle, and that the bulletin and successor survive reopening. The
standalone articles use their own English catalog text. The retail probe
checks saved article data and dispatch before drawing the News page.

##### Paired findings and federal investigation deadlines

A windowed macOS 1.6.9 probe reopened the scene 2 checkpoint and used the
native insertion routine at `0x100142270` to add a second findings event
at the existing deadline. After saving and reopening, neither entry ran
at equality. At plus one second the scheduler at `0x1001427f0` ran both
through `0x10011fc90`. Both published type-0 copies of the selected article
and left federal investigation deadlines four and eight hours beyond the
two-day offset. Separate runs checked the Arunmor and unaligned articles.

The next reopen retained both articles and both deadlines. The federal
handler at `0x10011fff0` published each report one second past its deadline,
using the same saved lead name. Two Act 4 scene 1 deadlines and both reports
survived another reopen. The probe used Ghidra revision
`1792887617858:2b0e7620:81` and a 1024 × 796 window. It staged the faction
and the duplicate deadline and exercised native scheduler and save callbacks.

The campaign startup check stages the tied findings on a separate saved
Arunmor branch. It exercises both report handlers through
`GameSession::prepareWorldUpdate` and checks strict deadline admission,
the saved report details and both successor insertions through reopening.

### Company and computer facts

Additional read-only recovery at standalone baseline `ce75f8c`, with the same
binary hash and saved Ghidra revision above, follows constructors and setters:

| Qualified function | Address | Observed contract |
| --- | --- | --- |
| WorldGenerator::GenerateCompany() | 0x0815aab0 | Calls GenerateCompanyName for a length check, then calls it again for the copied name. The first normal-path name is consumed/discarded. Draws size with RandomNormalNumber(20,20), growth with (10,20), alignment with (0,50), and supplies company type 2. |
| WorldGenerator::GenerateCompany(char*,int,int,int,int) | 0x0815a770 | Sets raw company fields, registers it, generates public/internal/mainframe/LAN hosts plus size-dependent access terminals, creates internal@<company>.net at its public host, marks that person untargetable and calls Grow(0). |
| Company::Company / SetSize / SetTYPE | 0x081030d0 / 0x08102660 / 0x08102680 | Constructor clears fields/history. Size is +0x178; company type is +0x17c. |
| NameGenerator::LoadNames / GenerateCompanyName | 0x0813ff40 / 0x08140830 | Loads company tokens from data/companya.txt and data/companyb.txt. Company naming scales one index from each pool at 0x0814085d and 0x08140867, composes `%s %s`, checks its 63-byte capacity, then removes the selected A token while B remains reusable. Empty A reloads from its resource before the next name. |
| NameGenerator::GeneratePassword | 0x0813fd80 | Draws a valid random index into the world's password array. The World constructors below establish its resource. |
| WorldGenerator::GenerateInternalServicesMachine | 0x08159230 | Creates a type-2 computer owned by the company, with raw `<company> Internal Services Machine` name. Trace speed uses (15,1.5). Trace action is 3 below size 5, 5 below 12, otherwise 9. Adds an admin record with generated password/security 1 and UserID difficulty from (45,6.75). |
| WorldGenerator::GeneratePublicAccessServer | 0x08159e60 | Creates the owner's type-1 `<company> Public Access Server`, trace speed from (-1,-0.1), with public message/company-data pages. |
| Computer::Computer | 0x0810b920 | Starts targetable, externally open and running as true. |
| Computer::SetIsTargetable / SetIsExternallyOpen / SetIsRunning | 0x08109a10 / 0x08109a30 / 0x08109a50 | Writes separate bytes +0xb4/+0xb5/+0xb6. |
| Computer::SetTraceSpeed / SetTraceAction | 0x081099d0 / 0x081099f0 | Writes +0xac/+0xb0 respectively, resolving the low-security filter's action comparison. |
| Security::AddSystem / UserIDScreen::SetDifficulty | 0x0811e540 / 0x08111600 | Creates an enabled type/level system; the UserID setter stores its independent difficulty. |

For the internal host, size >1 adds monitor type 4 with level
clamp((size-1)/3,1,5); size >8 adds proxy type 1 with
clamp((size-8)/3,1,5); size >10 adds firewall type 2 with
clamp((size-10)/3,1,5). The same generator creates page permissions and real
DataBank contents. Background file construction/placement remains separate
from the company-facts subset below.

MS2a1 maps these facts to optional `SessionState.companyWorld`, ordered
SessionCompany/SessionComputer values, the existing SessionHost targetable flag
and FileBank owner. The [body-10 contract](../content/npc.md#company-and-computer-facts)
stores raw identifiers/credentials/security rather than UI captions or transient
bypass state. Bounds and referential integrity belong in C++; choosing values,
company-name paths/pools/composition/reuse and RNG consumption belong in Lua.
No name resource path or generation fallback is added to C++ by this mapping.

Focused macOS record/storage checks exercise round trips, legacy unknown versus
known-empty data, malformed references/credentials and rejection without
fallback. They do not populate companies, authenticate an ordinary host or
establish native name/RNG parity. MS2a2 extends this storage mapping below.

### Selected company population

Read-only MS2a2 recovery at standalone baseline `1dca0df` retains the exact
project/program/hash and saved revision above. Fresh manager/MCP identity and
disk-hash checks agree. No Ghidra mutation or native execution was performed.

World constructors `0x08171c30` and `0x081715f0` load `data/wordlist.txt` with
`fscanf("%s\\n")` into World::CreatePassword `0x08170990`. Unlike LoadNames,
they do not remove the final array entry. LoadNames uses the same token scan and
unconditionally removes its last entry after EOF. Under the C scanf/feof
contract, this drops the final successfully read token from well-formed company
lists. The default Lua parser preserves that rule for A/B, keeps all password
tokens, and recognizes ASCII space/tab/CR/LF/form-feed/vertical-tab. Empty pools
fail explicitly; native asserts or makes invalid accesses. The first discarded
company name still undergoes the native capacity check.

GenerateCompany disassembly confirms binary32 stores of size and growth before
later conversion, with alignment converted directly from the extended result.
The temporary x87 control word selects truncation toward zero, not rounding to
nearest. RandomNormalNumber `0x08143d90` stores the running sum to binary32 after
each draw but retains the final pre-store extended sum for the formula. Bounds
are applied as max(mean-variation), then min(mean+variation), including the
public host's negative variation. No standard Gaussian is substituted.

GenerateValidMapPos `0x08155fd0` draws x from RandomNumber(593), then y from
RandomNumber(314), retrying non-land samples. It accepts at most the 33rd land
candidate when repeatedly occupied within one coordinate unit. GenerateLocation
`0x081564c0` draws four RandomNumber(1000) values after placement; argument order
puts the first draw in the rightmost IP component. Duplicate generated
addresses fail standalone integrity rather than replacing a live host.
VLocation constructors `0x08170000`/`0x081700e0`, paired with SetListed
`0x0816f670` and SetDisplayed `0x0816f680`, start new locations listed and
displayed. The public/internal generators do not override those defaults.

[company_world.lua](../../packs/org.hackerelite.base/scripts/company_world.lua)
owns the supported population, resource paths, token pools/reload/composition,
numeric choices, security thresholds, credentials and empty-bank capacity.
[prepareCompanyWorld](../../src/game/company_world.cpp) owns isolated candidate
operations, bounded mounted-resource access, reference validation and combined
RNG publication. GameSession applies it only to unknown company facts before
publishing an opening; Frontend supplies lazy mask/resource callbacks. The
[public contract](../content/world.md#selected-company-generation) defines
authoring semantics independently of native object layout. The three world
catalog IDs own company/public/internal display recipes; raw identifiers remain
separate from their formatted captions.

The company phase creates 30 ordinary companies. Each has one public host,
one internal host, one [mainframe](#central-mainframe-construction) and one
[LAN](#ordinary-company-lan-population). The mainframe and LAN have their own
files and logs. [Access terminals](#ordinary-company-access-terminals) follow
the LAN. Independent and date-only company preparation leaves Internal
Services file banks empty. Full warm-up calls the same constructor for all
30 ordinary and seven bank companies, before each company's mainframe.
`GenerateCompany` `0x0815a770` calls `GenerateInternalServicesMachine`
`0x08159230` after public access. That function fills the file bank, generates
paired source logs and then draws the administrator password. The selected
opening check verifies populated files and paired type-1 logs for the 37
generated Internal Services hosts. [Factory evidence](all-file-theft.md#empty-pool-native-target-birth)
[Initial stock history](#company-stock-initialization) follows the company
birth. Native warm-up remains outside this phase. There is
no recurring company-generation callback or saved name-pool VM state.

#### Company stock initialization

The pinned Linux x86 binary at revision `1792877132011:57ded7a6:3` gives
`Company::Company` at `0x081030d0` and `0x081031f0` twelve zeroed signed
prices at +4 through +0x30 and a zero month cursor at +0x34.
`WorldGenerator::GenerateCompany` at `0x0815a770` calls `Company::Grow(0)`
after the computers and the company mailbox. `GenerateCompany_Bank` at
`0x0815a9a0` calls that complete constructor before creating the public bank.

`Company::Grow` at `0x08102d40` computes
`size * ((100 + (days / 90) * growth) / 100)` using extended operations and
truncates the result with the x87 control word set to chop. It uses the actual
world month to write a quote using `ApplyVariance(size, 30)` at `0x08143e10`
and clamps the new quote to at least one. It records that month's zero-based
index. It backfills zero slots in reverse month order until reaching a
nonzero slot. Each backfill calls `RandomNumber(size)` at `0x08143e80`.
The zero-size bound still consumes a draw and returns -1. A fresh history
consumes twelve variance draws and eleven backfill draws.

The standalone initializer runs after the matching computer constructors and
before any next-company draws. It uses the selected stock rule and the staged
session RNG. [Independent vectors](../../tests/fixtures/company-stock-vectors.json)
cover the current quote and backward fill,
including zero size, wrapped months and the first nonzero stop. The financial
vectors include the draws before each public bank. The full opening uses
24 February for the birth date. The [first growth comparison](session-start-date.md#comparing-the-first-growth-callback)
tracks the resulting January quotes into the first warm-up callback.

The [independent vectors](../../tests/fixtures/company-world-vectors.json) use
synthetic name pools, rational arithmetic/binary32 stores and the standalone
integer RNG. They check the first two names/attributes, public/internal IP and
coordinate order, trace speed, login difficulty, capacity/password choice and
final draw state. These are operation/order checks, not native libc seed parity.
Focused macOS checks separately cover selected custom paths, Lua-owned lists,
pool reload, invalid discarded names, malformed declarations and late failure,
missing-state opening without implicit writes, new-world publication and fresh
process reopening under a replacement provider without resource access.

### Canonical target authority

Read-only MS2b1 recovery at standalone baseline `2701201` uses the same exact
project/program/hash, analyzed state and saved revision above. Fresh manager,
MCP project/metadata and imported SHA-256 reads agree. No annotations, repairs
or retail executable run occurred.

| Qualified native function | Address | Recovered boundary |
| --- | --- | --- |
| WorldGenerator::GenerateInternalServicesMachine | 0x08159230 | UserID leads to page 1. Main menu has File Server/page 2, View records/page 4 and View links/page 6 at security 10, plus Admin/page 7 at security 1. Admin has logs/page 3, security/page 5 and console/page 8 at level 1; Exit returns to page 1 at level 10. Creates the computer's admin/Password/Security=1 record and independent login difficulty. |
| UserIDScreenInterface::ProceedClick | 0x080b75b0 | Truncates visible name/code to 127/63 bytes, queries the computer's actual RecordBank, rejects missing credentials, installs returned security and follows next-page metadata. Exact name admin starts tracing. It also writes a login log, which remains unsupported here. |
| RecordBank::GetRecordFromNamePassword | 0x0811d7c0 | Sanitizes both inputs through MakeSafeField, then queries Name and Password. A remembered display string does not supply the account. |
| RecordBank::GetRecordFromName | 0x0811d8f0 | Also calls MakeSafeField for a name-only lookup. This establishes the credential query's semicolon-to-period correction; it must not use a separate unsanitized account table. |
| PasswordBreaker::SetTarget | 0x080d6810 | Empty visible name becomes admin. Looks up that computer's record, captures password/security and UserID difficulty, removes the task for a missing record/field, and starts tracing after valid setup when a monitor runs. |
| Agent::HasAccount | 0x08101b70 | Parses remembered codes, validates each against the actual remote RecordBank, then returns the lowest valid Security, or -1. Remembering a code alone grants no account. |
| RemoteInterface::RunNewLocation | 0x080aed20 | Checks running and external-open separately after creating the new remote. Offline disconnects/resets and displays page 8. A private computer permits the ghost computer's matching company, otherwise disconnects/resets and displays page 9. These connection outcomes belong to MS2b2. |

The [current API](../content/authentication.md#canonical-account-observations) maps the
record-bank queries to an owned SessionCompanyWorld snapshot in
[WorldAuthentication](../../src/game/world_authentication.cpp). C++ bounds and
phase-checks observations; Lua chooses matching, grants, difficulty and operation
thresholds. A known canonical bank, including empty accounts, takes precedence
over the initialized-host adapter. Authentication/credential providers still
activate through ContentSet and never fall back after custom errors or denials.
The returned credential name retains requested bytes, matching the tool's
captured name; only lookup is sanitized.

[SessionSecurity](../../src/game/session_security.cpp) passes canonical security
to the selected description rule and validates remembered route codes through
that same authentication owner. The default description preserves raw type,
speed, action and ordered systems; custom rules may change the description or
return unavailable. C++ does not lower ordinary caught-action bits to make a
disconnect-only implementation appear complete. Native warning mail/code
changes for action 3 and broader legal effects remain unsupported.

The snapshot/cache lifetime is an explicit standalone contract. Canonical facts
are immutable for an opened authority. Changed facts invalidate grants, pending
login/security publication and password work; reopening constructs fresh owners
from saved state. This does not introduce live account/security mutation or
serialized provider state.

Focused macOS checks cover default/custom account and description observations,
unknown versus known banks, invalid scopes/indices, errors without credential
leaks/fallback, native menu thresholds, lowest valid remembered-account security,
admin/monitor tracing, file permission and real Password Breaker work/discovery
followed by login against canonical facts. Stale authority/password targets fail
closed. These are kernel checks. C++ ordinary-host routing, four-entry menu,
offline/private presentation, actual copied-file UI and paid missions remain
separate MS2b2/MS3/MS4 acceptance.

### Connection admission and error screens

MS2b2a read-only recovery at standalone baseline `22bdebe` rechecks the same
exact project/program/imported SHA-256, x86 language/base and analyzed state.
The saved revision remains `1792877132011:770c9b27:3`, with no unsaved changes.
Manager doctor still reports its basename-versus-project-path mismatch; MCP
project inventory independently confirms `/Linux/uplink.bin.x86` in Uplink.

RunNewLocation `0x080aed20` resets the principal to Guest/security 10, creates
the remote, then tests running before externally-open. Offline disconnects and
resets the route, recursively opens the local remote, and runs local page 8.
Private targets compare the raw company with the ghost computer's company using
strcmp. Mismatch follows the same reset sequence and opens local page 9.
Connection::GetGhost `0x0811fa80` selects the penultimate route entry, not any
earlier matching company. Connection::Reset `0x08120a40` empties the route and
adds only the owner's local location. Connection::Connect `0x08120520` has already
set the remote host, begun attack/trace setup and written connection logs before
these remote checks. Log banks remain unsupported in standalone.

WorldGenerator::GenerateLocalMachine `0x081557a0` supplies page 8's Error 404 /
System not found and page 9's Failed to establish connection / External
connections not permitted messages, each with OK returning to local page 0.
MessageScreenInterface::Create `0x080a5400` places title/subtitle at 80,60/80,80,
body at 50,120 sized 400x245, and reveals it over 2000ms. The OK control is
40x20 at 300,370, from native strlen*10+20. ReturnKeyPressed `0x080a5890` and
Click `0x080a59e0` both follow next-page metadata.

The [connection API](../content/authentication.md#connection-admission) classifies the
running/private-company decision as Lua game policy in world.authentication.
The six copied inputs and three outcomes are a new standalone contract, not a
recovered native API. C++ keeps canonical facts, connection/security publication,
route reset and error presentation. The prepared security result retains the
Connect-before-admission order; no temporary target UI or live grant is published.
Missing initialized-host raw company facts do not imply same-company trust.
Their default adapters remain running/open; canonical company relays provide
the ordinary trusted route. Login, log mutation and other rejected-connection
side effects are not claimed by this slice.

Focused macOS checks cover offline priority, exact canonical company trust,
penultimate-hop selection, intermediate offline hosts, custom decisions,
invalid/forbidden/error results, stale/repeated publication and explicit disconnect.
Desktop's six connection scenarios use canonical facts at an existing supported
address to exercise actual quick-connect/map dial completion, native error
titles, reveal/close, trusted routes, custom allowance and provider/render
rollback without save writes. Captures with synthetic assets were inspected for
layout; they are not retail pixel comparisons. Arbitrary ordinary target routing
and its UserID/menu/file-server journey remain MS2b2b.

### Ordinary target interface

MS2b2b read-only recovery at standalone baseline `df5e446` confirms the same exact
project/program/imported SHA-256, analyzed x86/gcc metadata, base and saved
revision above. Manager status/instances and MCP agree on PID 9614. Doctor's
basename/path mismatch remains; exact MCP inventory confirms the program path.
No Ghidra or retail executable mutations/execution occurred.

GenerateInternalServicesMachine `0x08159230` supplies company-name main titles,
UserID's Log in subtitle and next page 1, and Internal Services Main Menu with
File Server/page 2, View records/page 4, View links/page 6 and Admin/page 7.
The first three have security 10, Admin security 1. Tooltips are Access the file
server, View the records stored on this system, View all links available on this
system and Enter administrative mode. File Server uses subtype 6, subtitle File
server and next page 1. These are computer screen facts, not choices made by the
authentication provider.

Fresh MenuScreenInterface::Create `0x080a4830` confirms threshold comparison,
dimmed/no-callback denial, native icon/text identities and movement. Four rows
use accumulated 1000/count durations, hence 250/500/750/1000ms; final icon/text
positions are 100,130+30i and 140,125+30i. FileServerScreenInterface::CloseClick
`0x0809b360` parses the screen's next page and computer address and calls
RunScreen. It contains no test-machine IP. Existing [UserID recovery](internal-services-entry.md)
and [file-bank recovery](file-server.md) retain the shared form, task, row,
firewall, scrolling and lifetime contracts.

[RemoteComputer](../../src/app/remote_computer.cpp) maps canonical type 2 to a
company screen before considering initialized IP adapters; other canonical
types remain unsupported destinations. [Desktop](../../src/app/desktop.cpp)
preflights selected permissions, navigation and screen/header/map replacement.
[FileServerPage](../../src/app/file_server_page.cpp) uses the route's actual bank,
company title and next page 1, retaining initialized-test captions/aliases only
for that adapter. [The pack contract](../content/authentication.md#ordinary-target-interface)
owns the catalog IDs. This adds no Lua UX behavior, host or persisted field;
base 0.130.0 retains runtime v128, nineteen behaviors and forty-one exports.

The focused local macOS journey creates targets through a selected Lua company
provider, discovers the canonical admin password through the real HUD tool and
UserID target, logs in, opens the four-entry menu, downloads Data from its bank,
places it in Memory, returns/disconnects and reopens the saved session. Distinct
cases cover reader/limited security, selected file denial, raw file-name
collisions with test aliases, private direct/trusted-map routes, offline rejection
and menu/file text or missing-bank rollback. It asserts exact four-row arrival
boundaries. This is a synthetic target journey, not ordinary offer generation or
the paid/restart milestone. Public type-1 destination screens, record/link/admin
page mechanisms, remote logs and broader caught consequences remain unsupported.
UserID/menu/file captures with synthetic fonts/art were inspected for placement;
they do not establish retail visual or audible parity.

### Employer mail delivery

MS2c read-only recovery at standalone baseline `1a066f5` confirms the same exact
project/program/imported SHA-256, analyzed x86/gcc/base metadata and saved
revision above. Manager status/instances and exact MCP agree on PID 9614;
doctor retains its basename/path mismatch. No Ghidra mutation or retail execution
was performed.

WorldGenerator::GenerateCompany `0x0815a770` creates an ordinary Person named
internal@<raw company>.net at its public server and marks it untargetable. This
does not depend on generating, assigning or retaining a mission. World::GetPerson
`0x08170870` checks the player handle first, then BTree<Person*>::LookupTree
`0x08172340`, which uses strcmp. Message::Send `0x08163620` stamps the date and
calls GiveMessage for a known person; unknown names bounce to the original sender.

Person::Update `0x08163a20` consumes at most one queued head, scans live missions
in index order for exact contact and full-description body substring, then uses
the existing evaluator. Successful removal still skips the shifted adjacent
index; a duplicate arriving after removal has no job to reward. World::Update
`0x081702f0` retains the strict current-date-after-cursor gate and current+2
deadline. Existing [mail recovery](mission-mail.md) owns payment/rating/target
and response ordering.

In the pinned Linux x86 program at revision `1792877132011:57ded7a6:3`,
UpdateBTree `0x08058860`, ConvertToDArray `0x08059f80` and
RecursiveConvertToDArray `0x08059f00` walk the person tree in root-left-right
order. GeneratePlayer `0x08155e70` inserts the Player under `PLAYER`, and
Person::Update returns before reading that inbox. Standalone reconstructs the
tree from the saved actor references and their raw names, including `PLAYER`.
It consumes eligible mail in that order, followed by unattributed older
submissions in raw mailbox-key order. The [incoming-mail check](../../tests/incoming_mail.cpp)
compares settlement and response order for three simultaneous recipients across
a saved round trip. A capture defines the cohort available to this sweep.

[MailRule](../../src/game/mail_rule.cpp) exposes an owned, bounded list of raw
canonical company mailbox IDs only during selected world.mail route calls.
[SessionMail](../../src/game/session_mail.cpp) supplies those facts for Send,
queued dispatch and document mail, independently of current assignments or
display text. Default Lua matches exact IDs after player/Uplink aliases. Custom
providers can recognize different IDs or deny; they never receive an implicit
default fallback. The [API](../content/mail.md#canonical-employer-routing)
defines scope, validation and failure behavior. Base 0.131.0/runtime v129 require
world-mail-v3; nineteen behaviors/forty-one exports, body 10 and RNG/numeric
semantics are unchanged. C++ still owns queues, snapshots and publication;
this adds no UX Lua host, new reward callback or persisted field.

Focused macOS checks cover canonical/unknown/UTF-8/exact-case recipients,
custom observation/denial/error/scope behavior, stale mailbox publication,
full/half/already-paid assignments, target hiding, duplicate heads and unmatched
post-removal mail. Saved pending ordinary submissions reopen under changed
company/mission display text and produce the same canonical effects. Desktop's
synthetic ordinary assignment uses the real Reply, attachment picker, Send,
strict deferred dispatch, 101-credit payment, reply sender and target hiding.
These do not populate the ordinary board or establish the generated paid
mission/restart milestone. Those remain MS3/MS4.

### Single-file theft

MissionGenerator::Generate_StealSingleFile `0x0813cfb0` rejects an employer whose
raw identity matches the target owner. It chooses difficulty, payment, acceptance
rank, file size/name/encryption and a description variant. It creates real Data
in the target bank, expands capacity if placement fails and randomizes placement
unless the player is currently connected to that target. It then creates the
mission, its public/full text, contact, completion target and target link, and
publishes it through CompanyUplink::CreateMission `0x08103920`.

The contact uses the employer's raw identity, independently of its display text.
Creation-date random draws occur even when the resulting backdated date is not
used. The generator applies that date only while Game::IsRunning is false;
CreateMission supplies the current date for an unset creation date. Preserve
these branches when recovering startup versus live generation.

NumberGenerator::RandomNormalNumber `0x08143d90` uses twelve rand calls, float
accumulation and a bounded result, rather than a standard-library Gaussian.
Disassembly confirms the float stores and lower/upper comparisons. The current
SessionRandom uses its own deterministic integer stream. This recovery does not
establish seed-for-seed native RNG parity, complete float-to-integer vectors,
probability-table bytes or name-generation equivalence at the planning checkpoint.
The bounded MS3 recovery below establishes the delivered expressions and inputs;
it does not establish complete native-world or seed parity.

### Single-file target birth

Read-only checks of the pinned Linux program at revision
1792877132011:57ded7a6:3 confirmed the empty-pool path. The single-file
branches of Generate_StealFile (0x0813ed20) and Generate_DestroyFile
(0x0813dad0) call GetRandomLowSecurityComputer (0x0815a400) with mask 2
after the family draw. GetRandomComputer (0x0815a0d0) walks the computer-name
index, resolves each name and filters by mask, targetability, running state
and Government ownership. With an empty filtered pool and a nonempty global
index, it calls GetRandomCompany and GenerateComputer (0x0815a050).
Mask 2 calls GenerateInternalServicesMachine. The new target returns without
a selection draw. The caller rejects a target owned by the employer before
running the single-file constructor.

The [standalone selection](../content/missions.md#single-file-target-selection)
retains the birth when no offer follows. A protected newborn leaves no offer
when the remaining pool cannot yield an eligible target. The generation check
compares both factory declines against the isolated birth and its expected RNG.

A local Ghidra replay used the same fixture with the single-file branch
selected. The compiled low-security selector
checked the newborn's Proxy and Firewall. Both same-owner cases kept the
registered computer and location and returned null after 137 draws.
Both different-owner controls reached the single-file constructor after
the same number of draws. [ALL-file birth fixture](#all-file-target-birth-on-a-same-owner-decline).

Two further controls set the fallback owner's size to 20. The factory built enabled
Monitor, Proxy and Firewall devices and set trace action 9. Registration
still completed. The running Proxy sent the low-security selector back to
`GetRandomComputer` after the same 137 draws. The replay stopped at this
second lookup. The standalone `mission-generation-contract` covers this
fixture shape with its bounded exhaustion rule and verifies that the
newborn and RNG survive a save round trip when the pool has no eligible
target.

### Live bypasses in single-file selection

In Linux `/Linux/uplink.bin.x86` revision `1792877132011:0c9fe5fc:3`,
`WorldGenerator::GetRandomLowSecurityComputer` (`0x0815a400`) calls
`Security::IsRunning_Proxy` (`0x0811e400`) and `Security::IsRunning_Firewall`
(`0x0811e3e0`). Both delegate to `Security::IsRunning` (`0x0811e310`).
A device of the requested type counts only when its enabled byte at offset
`0xc` is set and its bypass byte at `0xd` is clear. The selector also rejects
trace actions above 7, reading the raw action at `Computer+0xb0`. The
single-file theft and deletion generators use this selection before checking
the employer's ownership. The ALL branches take a separate path.

The selected `org.hackerelite.base:missions.generate` rule uses the
`system_running` host for both checks. `SessionSecurity` supplies the connected
computer's transient bypasses during scheduled generation. The
`mission-generation-contract` fixture connects to a synthetic Internal Services
target and runs the bypass tools. It checks that a running device prevents an
offer, then verifies that bypassing both devices publishes the named-file theft
or deletion and its Data without changing the saved enabled flags.

#### Tied security reset and single-file generation

In the same Linux revision, scheduler insertion at `0x08169de0` leaves
equal-date entries in insertion order. The type-3 notification
(`0x0816cd70`) calls `Computer::CheckForSecurityBreaches` (`0x0810aec0`).
A running computer with a disabled system takes `ChangeSecurityCodes`
(`0x0810ac40`). For Internal Services it rotates the admin password and
enables each device. `SecuritySystem::Enable` (`0x0811f620`) writes the
enabled byte at `0xc`. It preserves the bypass byte at `0xd`, which the
single-file selector reads separately. A reset before generation can put
a disabled Firewall back in service even while the Proxy remains bypassed.

`mission-generation-contract` reopens equal-date callbacks in both saved
orders, then activates Proxy Bypass on the synthetic target. It checks the
strict deadline and stages both effects in one update. With generation
first, the open target receives the deletion job and its Data before the
Firewall comes back online. With reset first, the generator rejects that
target and draws the employer's own server, which gives no offer. Both
orders retain the live Proxy bypass, publish the enabled Firewall and
keep one deadline for each callback. The reset-first RNG assertion uses
the standalone stream with a fixed synthetic password pool.

### ALL-file target birth on a same-owner decline

Linux `/Linux/uplink.bin.x86` revision `1792877132011:57ded7a6:28` uses mask
`0x46` on the ALL branch of `Generate_StealFile` (`0x0813ed20`) and
`Generate_DestroyFile` (`0x0813dad0`). `GetRandomComputer` (`0x0815a0d0`)
draws a company when its filtered pool is empty. `GenerateComputer`
(`0x0815a050`) tests bit 2 before bits 4 and 64, so it builds Internal
Services and returns that computer without a separate target draw. The
two callers compare the newborn's owner with the employer before entering
the offer constructor. A match keeps the birth and returns null.

`mission-generation-contract` exercises both declines with synthetic
rank-1 worlds and the standalone RNG. Each result matches the selected
Internal Services birth on the RNG state immediately after the type,
employer, ALL and owner draws. The new computer and RNG survive a record
round trip with no new offer or delivery server.

A local Ghidra replay entered the pinned Linux x86 explicit-kind dispatcher
at `0x0813ef50` with one stopped computer and two eligible companies. The
compiled target selector found an empty mask `0x46` pool. The employer, ALL
branch and fallback owner used one draw each. `GenerateComputer` selected
the compiled Internal Services factory at `0x08159230`. Native registration
inserted the new location and computer into the world trees and linked the
location to the computer name.

Both same-owner requests returned null after 137 draws. The new running
type-2 computer, its location link and the original stopped computer were
still registered. The child requested nine pages and a 100 Gq data bank.
It placed five 6 Gq files and appended one administrator record. The
adapters supplied the index views, placement coordinates, samples and
low-level screen, collection and record operations. The different-owner
controls used the same number of draws and reached their ALL-file offer
constructors. The probe stopped those controls at constructor entry.

### Matched file declines and the trace-action boundary

A Ghidra replay of the pinned Linux x86 program ran the rank-1
dispatcher at `0x0813ef70`, the employer and computer selectors, and
the theft and deletion branches at `0x0813ed20` and `0x0813dad0`.
It used the two-company standalone test fixture's names, types and
index order. The probe supplies the world lookups and portable RNG
samples. It applies the native truncation result after Ghidra's
emulated x87 conversion.

| Portable seed | File branch | Draws | Final RNG state |
| ---: | --- | ---: | ---: |
| 5 | ALL deletion | 4 | 1372557852 |
| 6 | Single-file deletion | 4 | 2238538583 |
| 9 | Single-file theft | 4 | 3273282547 |
| 23 | ALL theft | 4 | 3690967098 |
| 35 | Single-file theft with a trace-action retry | 5 | 705069596 |

Each call returned null at the same-owner check. Seed 35 first selects
Another Internal. With trace action 8, the low-security selector retries
and picks the employer's own Internal Services. With trace action 7,
it passes Another Internal to the single-file theft constructor after
four draws. The native probe stops at that constructor entry.
`mission-generation-contract` checks the five RNG endpoints and
unchanged world facts on decline, then checks that action 7 publishes
the single-file theft offer at the originally selected target.

Separate calls to the native explicit-kind dispatcher at `0x0813ef50`
returned null for types 0, 6 and 9 after one employer draw each. These
calls bypass the rank-weighted selector. Type 6 reaches the null
factory at `0x0812f060`. The other two take the switch's empty branch.

<a id="scaled-ordinary-mission-selection"></a>

In the pinned Linux program, `WorldGenerator::GetRandomCompany` at
`0x08154c80` passes the full company index extent to `RandomNumber(int)`
at `0x08143e80`, then rejects ineligible companies. `GetRandomComputer`
at `0x0815a0d0` passes the filtered computer count to the same scaler,
or takes the company draw and returns the newborn directly for an empty
pool. `GetRandomLowSecurityComputer` at `0x0815a400` retries the computer
lookup after the Proxy, Firewall and trace-action checks. The two file
dispatchers at `0x0813ed20` and `0x0813dad0` use that scaler with bound
2 to choose the single-file or ALL constructor. Both starters call the
same company and low-security selectors.

The default `missions.generate` applies the
[Linux bounded conversion](session-start-date.md#bounded-draw-arithmetic-across-builds)
to portable 31-bit draws for those selections. This also covers the
computer choices for bank, framing and removal jobs. A rejected company
or protected computer consumes its draw, and a single eligible entry
still consumes one. The fallback keeps its child RNG stream and returns
the newborn without a target draw.

### MS3 initial supported offers

Recovery uses the same exact project/program/hash above. The current MCP project
is Uplink, open program `/Linux/uplink.bin.x86`, gcc/x86:LE:32:default, base
08048000, 6710 functions, analyzed true, revision 1792877132011:770c9b27:3,
unsaved false. Manager reports Ghidra 12.2/MCP 7.0.0 and live PID 9614; its doctor
still compares the exact program path with a basename response and reports that
check as false. Exact-path metadata/function/options reads succeed and confirm
the imported SHA-256. No native program annotations or repairs were made.

Initialise `0813f020` addresses eleven 17-int32 tables at `081b8580 + type*0x60`.
Their little-endian bytes were read and mapped to the default Lua weights.
Probability::GetValue `08055f30` performs signed-integer load, extended multiply
by binary32 2^-31 and 100, then truncates with x87 control word 0x0c. It selects
the first cumulative half-open interval, falling back to type 0. There is no
binary32 store of that product. Type choice precedes random employer choice;
the employer draw still occurs for unsupported types. StealFile `0813ed20`
then draws RandomNumber(2); zero selects low-security single-file theft, one
selects ALL-files. Matching raw employer/target ownership returns no job.

At Knowledgeable (rank 8), the nonzero ordinary weights are 5 for type 3,
15 for type 4, 20 each for types 7 and 8, and 40 for type 10. The framing
row, type 5 at `081b8760`, first has weight 40 at rank 9. The remove-user
row, type 10 at `081b8940`, starts one rank earlier. The offer's viewing
rank is checked separately from generation. Rank 10 drops type 4. Ranks
11 through 16 share the same weights, 5 each for types 1–4 and 20 each for
types 5, 7, 8 and 10.

GetRandomCompany `08154c80` samples the full company index array until it finds
a nonzero-type company outside Player/Government/Uplink/Sample Company and the
plot companies. The company index conversion at `08162990` walks the tree in
preorder through `08162910`. PlotGenerator::IsPlotCompany `08144680` names ARC,
Arunmor and Darwin Research Associates. GetRandomComputer `0815a0d0` filters by type mask,
targetable/running and non-Government ownership before drawing. LowSecurity
`0815a400` repeatedly chooses from that pool until neither proxy nor firewall is
enabled and trace action is at most 7. It does not test trace speed or openness.
Both starter factories (`0815a520`, `0815a450`) call the same company selector.
The standalone company pool retains excluded positions in preorder for the
rejection draws. The generated mainframe check crosses a rejected position and
compares the two selected companies and the complete fallback birth against
the isolated constructor. Both starter variants check the rejected draw with
the same tree layout.
The current empty-pool path is described under
[single-file target birth](#single-file-target-birth).

StealSingleFile `0813cfb0` and its disassembly establish this order:

1. Truncate extended normal(2,2), clamp difficulty to at least 2. The native
   minimum viewing rank is min(difficulty,10).
2. Mean payment is difficulty*900; variation is its extended product with double
   0.3, stored to binary32. normal(mean,variation) is stored to binary32, truncated
   to int and divided/multiplied by 100 with truncation toward zero.
3. Draw acceptance increment RandomNumber(2), cap difficulty+increment at 10.
   Draw file size normal(difficulty, float(difficulty/3)), store to binary32,
   add 1 in extended precision and truncate. The difficulty-below-2 branch uses
   fixed mean 1800, variation 540, size mean 2 and binary32 variation 0.6666667.
4. GenerateDataName `0813fae0` uses the first three bytes of the **computer name**
   plus `-data-` and RandomNumber(99999), giving suffixes 0..99998. These are
   identity bytes, not formatted catalog text. Difficulty 2 has encryption 0;
   other difficulties draw/truncate normal(difficulty,float(difficulty>>1)),
   capping at 7. Data is type 1, compression 0, version 1 and software type 0.
5. If FindValidPlacement `08111b80` fails, grow by file size+2. InsertData
   `08112a50` chooses a random entry index for a nonempty bank, moves an occupied
   entry to the end and fixes its memory indices, then installs the new file.
   Empty-bank insertion consumes no index draw. RandomizeDataPlacement `08112720`
   first compacts live files into a temporary array; DArray<Data*>::DArray
   `08112fb0` starts with growth step 1, and PutData `08113210` grows by that step.
   It performs two index draws per live file, swaps valid differing indices,
   then packs Data contiguously from zero. A currently connected target skips
   this shuffle; the delivered generator runs only in a disconnected new world.
6. Draw one of three descriptions, then backdate by RandomNumber(96) hours and
   RandomNumber(60) minutes. Backdating draws occur even when a running game's
   publication uses the current date. This slice only publishes startup dates.
   Native maximum negotiated payment truncates the x87 product of payment and
   binary64 1.1. MS7a2 now supplies the durable terms through selected fact
   preparation; Contact negotiation remains pending.

<a id="scaled-single-file-draws"></a>

In the pinned Linux program, `Generate_StealSingleFile` at `0x0813cfb0`
and `Generate_DestroySingleFile` at `0x0813c520` both call
`NumberGenerator::RandomNumber(int)` at `0x08143e80` for acceptance,
description, hour and minute. `GenerateDataName` at `0x0813fae0`,
`InsertData` at `0x08112a50` and `RandomizeDataPlacement` at `0x08112720`
call the same scaler for the filename suffix, insertion index and shuffle.
The default applies the
[Linux bounded conversion](session-start-date.md#bounded-draw-arithmetic-across-builds)
to the portable stream. An empty file array skips the insertion draw.
A connected target skips only the shuffle, and live offers consume both
date draws before using the current date.

Default `missions.generate` is game policy, including naming, 17-rank weights,
20 attempts, eligibility, numeric choices, file growth/insertion/shuffle choices,
templates and newest-first/stable-equal-date insertion. C++ owns bounded copied
observations, indexed file mutation/relayout, stable IDs, text authority and
atomic opening publication/persistence. Catalog IDs are
`missions.theft.description.rival/remote/research`, `missions.theft.public`,
`missions.theft.details`, plus existing company/rank recipes. The module is
activated through ContentSet; replacements have the same hosts and no fallback.
No new save schema or UX host is added. Assigned text now permits extra named
arguments while retaining exact target_file/contact facts.

Deliberate subset differences: only unencrypted named-file theft is executable;
encrypted jobs, ALL-files and other families produce no supported offer and no
target Data. They do not get a reroll or redistributed type weight. Their native
downstream mutations/draws are omitted, so later standalone draws cannot match
the full native sequence. Bankless targets are also skipped; private targets
remain eligible, using the delivered same-company relay admission. Company
and computer ordering is the saved provider order, without the omitted native
tree/population. Initial background files, banks/NPC/plot population, native
calendar warm-up and probabilistic simple starter A/B calls remain omitted.
The 20-attempt subset can legitimately leave an empty board; it guarantees no
fixed mission count. SessionRandom remains the documented standalone sequence.
This recovery proves supported control flow and numeric stores, not native seed
parity or full startup distribution.

The synthetic contract compares five seeds against an independent rational/
binary32 model for filenames, payment, size, ranks, dates, file IDs, capacity,
placement, ordering and final standalone RNG. Separate custom generation changes
title, terms and capacity, with late error/budget/cancellation/invalid output
rollback. New opening and record/reopen checks retain generated file/offer facts
and preserve saved empty boards even under a newly failing generator. These are
kernel/API checks. The paid UI/restart check is recorded below.

### MS4 paid mission UI and restart

[mission-journey-contract](../../tests/mission_journey.py) exercises the existing
C++ Desktop with selected default company/mission generation, authentication,
software purchase, password/copier tasks, admission and mail dispatch. It creates
30 companies and 60 computers through the actual new-session preparation path.
Public fixtures supply an all-land mask, 64 synthetic prefix tokens, two suffix
tokens and three password tokens through mounted data resources. They do not
replace the default company rule or manufacture an offer, assignment, objective
file, earned rank or reward. The fixture enters an already booted Desktop;
onboarding and the tutorial daemon's chapters are separate checks.

The journey buys Password Breaker v1 for 1500 credits in the shop, uses it on the
Test Machine, downloads/stores the real starter Data, and uses mission Reply,
attachment selection and Send. Deferred completion earns score/rank 2 and adds
the zero-payment bank log. This supplies actual Beginner access to the board;
the check never assigns that rank directly. The starter's stored completion
target is Internal Services, independently of its file's Test Machine location.

It then selects a generated offer in the board, waits for public terms, accepts
the captured ID, and follows its actual target link. The named objective comes
from the target FileBank. Password discovery records the canonical admin code;
the player disconnects and reconnects with that code before copying. Routes use
existing InterNIC/public Uplink/Internal Services/bank bookmarks and, after the
starter, the Test Machine bookmark. There are no invented public-host links.
The copier's HUD-selected instance downloads the file, Memory stores it, and
its visible Close control retires the task. A second real Reply/attachment/Send
queues owned Data and the claim before the world gate publishes the payment.

Fresh reads of IsMissionComplete_StealFile `081323e0` and MissionCompleted
`0812f480` retain the reference identity/revision above and confirm exact title,
zero encryption, payment/status, score changes and target hiding. The independent
expectations use raw terms and canonical state, not rendered captions:

| Result | Default rules | Custom generation/mail replacements |
| --- | --- | --- |
| Generated file | Default name, three GQ | Lua-owned-brief suffix, four GQ |
| Advertised payment / actual award | 2200 / 2200 | 777 / 794 |
| Final cash after the 1500 purchase | 3700 | 2294 |
| Uplink score / rank | 4 / Beginner | 8 / Novice |
| Inbox / bank logs | 4 / 3 | 5 / 3 |

Both retain Neuromancer score 0/rank 5 and credit rating 10. The custom rule adds
17 to company payment and four to its score award while preserving starter
policy. Its file/title/terms and outcomes travel through the same C++ controls,
tasks and publication path. There is no custom UI host or direct balance update.

Assertions cover same-ID transfer, unchanged other offers, no upfront payment,
deferred queue admission, actual copied metadata/source preservation, payment
log metadata, response sender, queue/assignment removal, target hiding with its
saved link retained, and Finance/Status/MailReader presentation. The game clock
and tracing remain active. Updates run at 101-ms test intervals; painting occurs
every fifth update and before every input, with additional captured frames.
The check waits for Status and mail-header reveals rather than changing them.

After saving, a fresh process loads without a factory or company source. Before
any frame advances, its complete encoded canonical record must match the saved
SHA-256. Domain assertions and Finance/Status/employer-reply controls run again;
transient tasks, security and grants must be absent. Python compares profile and
session bytes/timestamps before and after the restarted UI inspection.

The focused macOS build and named CTest passed for default and custom journeys.
The final mail-header and unchanged-rating assertions were also checked in both
saved-state scenarios
with GOG Linux retail graphics/fonts on macOS. Those captures were inspected for
the cash, rank, sender, subject and payment body. Retail replay uses the saved
synthetic world; it does not regenerate it from retail token pools or establish
native world, raster, physical-input or audible parity. Retail files, captures
and generated profiles remain outside tracked fixtures. Base 0.132.0/runtime
v130, twenty providers/42 exports and record body 10 are unchanged.

Build `mission-journey-contract` and run its named CTest. The Python driver also
accepts `--retail linux DATASET` to use retail resources for the fresh-process
presentation check. Direct driver invocations can set SDL_VIDEO_DRIVER=dummy,
SDL_RENDER_DRIVER=software and SDL_AUDIO_DRIVER=dummy as the registered CTest does.
Caught-hack actions beyond 0/1, passive tracing, other objective families and
recurring mission generation remain outside this checkpoint. The initialized
bank has no world-authentication account table, so that relay is currently an
unregistered hop; stored Internal Services and discovered Test Machine accounts
are recognized. MS5 adds scheduling rather than treating this one-shot custom
result as recurring gameplay acceptance.

## Admission and negotiation

| Qualified function | Address | Observed contract |
| --- | --- | --- |
| BBSScreenInterface::AcceptClick | 0x0808b7f0 | No selection is inert. acceptRating=-1 requires Contact. Type 6 addressed to PLAYER rejects. Otherwise compare Uplink rank to automatic-accept rating, independently of viewing rank. Give the same mission to the player, remove it from available offers, clear selection/details. |
| Agent::GiveMission | 0x08101cf0 | Append the same mission to assigned missions. Status 1 pays signed payment/2 upfront; status 2 pays full payment; status 0 pays nothing. Grant every mission link and code. |
| BBSScreenInterface::ContactClick | 0x0808b580 | Require selection, configured contact page, minimum viewing rank and the type-6/PLAYER exclusion. Open interface type 14 and pass the mission as Contact type 1. |
| ContactScreenInterface::SetMission | 0x080950d0 | Snapshot original payment/status and reset negotiation-attempt flags. Read criminal-record Convictions. Rank equal to minimum plus a conviction newline restricts the available choices to refusal/exit. Missing criminal facts cannot be assumed clean. |
| ContactScreenInterface::AskQuestion | 0x08094380 | Recheck live offer availability for each choice except exit. Information, higher payment, upfront terms, agreement and refusal have distinct effects. |
| ContactScreenInterface::Update | 0x08093bd0 | Present queued chat with fourteen lines, one caption animation at a time, at strlen*5 ms. Presentation belongs in C++. |

Negotiation policy uses conditional random draws. More-money threshold is
`(rank-3-acceptRating)*30+90`; half-upfront uses `(rank-7)*10+100`, and
all-upfront uses `(rank-10)*10+100`. Threshold at most zero rejects without a
draw. Thresholds at least 100 succeed without a draw. The middle branch compares
scaled RandomNumber(100) inclusively to the threshold at `0x080947b2` for more
money, `0x08094617` for half upfront and `0x08094686` for all upfront. More
money requires a nonzero maximum payment distinct from current payment. A money request consumes its attempt
even when rejected. Half/all upfront share one attempt flag.

Agreement transfers the mission without repeating automatic-accept rank checks.
Explicit refusal restores the opening payment/status when the offer still
exists. ContactScreenInterface::Remove `0x08093e70` and destructor `0x08094f50`
do not contain the same rollback. Navigation/disconnect must not be assumed
equivalent to refusal. Interruption behavior needs a focused standalone contract.

## Completion, failure and schedules

MissionGenerator::IsMissionComplete `0x081325e0` dispatches types 0 special,
1 steal-file, 2 destroy-file, 3 find financial data, 4 change data, 5 frame user,
6 trace user, 7 change account, 8 remove computer, 10 remove user and 20 fine.
This is a dispatch inventory, not recovery of every evaluator. Type 9 has a
probability input but no ordinary generation/evaluation branch in these reads.

The named-file branch at IsMissionComplete_StealFile `0x081323e0` agrees with
the existing [mail contract](mission-mail.md): exact attachment title and zero
encryption succeed; positive encryption requests retry; missing/wrong Data does
not complete. The ALL marker has a separate evaluator. Completion remains
deferred through recipient mail, with payment/status, ratings, consequences,
replies and mission removal in the established order.

MissionInterface::AbandonClick `0x0807c890` first arms confirmation, then rechecks
the captured mission, fails it, removes/deletes it and closes. MissionFailed
`0x0812f100` subtracts twice difficulty from Uplink score and sends failure mail;
it does not own removal. Fine type 20 has a separate legal consequence branch.

| Scheduled behavior | Native anchor | Recurrence and effect |
| --- | --- | --- |
| New ordinary offer attempt | NotificationEvent::GenerateNewMission 0x0816cf80 | Type 2, prior event date +720 minutes. Calls ordinary generator once. |
| Player deadlines | NotificationEvent::CheckMissionDueDates 0x0816c4c0 / Agent::CheckMissionDueDates 0x08100be0 | Type 4, prior event date +1440 minutes. Strictly overdue nonnull dates fail/remove missions, including adjacent overdue entries. |
| NPC uptake | NotificationEvent::GiveMissionToNPC 0x0816bcf0 | Type 6, prior event date +480 minutes. Pick a real agent; filter rank/type/contact, transfer priority jobs immediately or choose among eligible jobs older than seven days; schedule an attempt. |
| Offer expiry | NotificationEvent::ExpireOldStuff 0x0816ca70 | Type 8, prior event date +10080 minutes. Remove offers strictly older than creation+43200 minutes. The backward loop stops before index 0. It also maintains other world objects; these are not part of a board-refresh callback. |

ScheduleStartingEvents `0x0816b5a0` initially registers these event types at the
current world date. Mission constructor `0x08105ae0` leaves due date null;
SetDueDate `0x08104cf0` has one direct caller, Generate_PayFine `0x08135b10`.
There is no evidence for imposing deadlines on ordinary single-file jobs.

World::Update `0x081702f0` updates world objects before scheduler/plot under its
strict date gate. EventScheduler::UpdateProcessEvents `0x08169b70` detaches the
strictly due prefix before running it. Update `0x08169ce0` makes at most two
passes, repeating only when the pending-list count shows event-list changes.
ScheduleEvent `0x08169de0` retains equal-date insertion order, as recovered in
[interest scheduling](loan-interest.md). A large clock jump is not an unlimited
catch-up loop. Session-clock's native next-event clamp remains a separate gap.

## Persistence and unresolved recovery

Mission::Save `0x081044b0` includes objective fields, creation date, employer,
contact, description, payment/max payment/status, ratings/difficulty/priority,
public/full details, information answers, links/codes and optional due date.
Standalone storage should retain semantic facts without reproducing native
object layout. Current SessionMission lacks several of these facts.

Before implementing each affected slice, finish company/target construction and
credentials, numeric/name vectors, rank-weight bytes, target placement and data
capacity rules. Recover Contact interruption explicitly. Other objective
evaluators, NPC attempt consequences, priority generation and plot missions
remain separate. Preserve the index-0 expiry oddity until a deliberate correction
is justified and documented.

These are static native findings, not a native execution, seed comparison,
complete retail-world simulation or gameplay parity result.

## MS5a scheduled generation

Fresh exact-program metadata and Program Information reads retain the reference
identity above, including the imported SHA-256 and analyzed=true. Manager status
and instances respond; doctor still reports the qualified-path/basename mismatch.
Read-only function recovery uses the same project/program and unchanged imported
binary. No native process was executed and no annotations were written.

| Qualified function | Address | Verified behavior |
| --- | --- | --- |
| NotificationEvent::GenerateNewMission | 0x0816cf80 | One GenerateMission call, then type-2 successor at this event's date +720 minutes, even if no job resulted. |
| NotificationEvent::ScheduleStartingEvents | 0x0816b5a0 | Initial type 2 precedes type 9 at equal current dates. Types 5/7 have separate monthly 01:01:01 starts and are not loan interest. |
| EventScheduler::ScheduleEvent | 0x08169de0 | Insert before first later date; retain equal-date insertion order. |
| EventScheduler::UpdateProcessEvents | 0x08169b70 | Detach entire strictly due prefix before any callback. Stop at first non-due head. Compare original size minus detached count with remaining size after callbacks. |
| EventScheduler::Update | 0x08169ce0 | Repeat only when that size comparison changed, at most twice total. |
| World::Update | 0x081702f0 | Date update, strict world gate, computer/people updates, scheduler, plot; then gate=current+2 seconds. |
| EventScheduler::GetDateOfNextEvent | 0x08169ad0 | Return the first event's date field by pointer, not a temporary copy. |
| Date::Update | 0x08121e00 | Normal speed ignores event head. Fast branches compare the actual head with proposed time/current time. |
| World::ForceNextUpdate | 0x081703a0 | Set next world gate to current date minus one second. |

Decompiler control flow and Date::Update disassembly at 0x0812203c..0x081220b9
prove a consequential alias: the fast non-overdue branch first AdvanceSecond(head,
1), then reads that same date and passes GetSecond(head)+1 to SetDate(current).
Thus the pending event advances one second and world time reaches its original
date+2. It is not simply current=head+1. The actual queue is not resorted after
this mutation. An already overdue head instead advances current by one. Both
branches force the world gate; an exactly equal proposed/head date takes the full
step without forcing or shifting. Successors use the possibly mutated event date,
so fast stepping can move recurrence phase. The strict comparisons and native
1/303/3903/86583 steps are retained.

The supported implementation queues type-2 generation and type-9 interest only.
C++ owns ordered canonical events, monotonic insertion IDs, bounded detach/dispatch,
checked date/head/cursor application and atomic world publication. Lua owns the
clock decision, missing generation phase, successor cadence and attempt contents.
Default live generation makes one attempt through the recovered weighted selector,
retains discarded backdate draws while publishing current time, and skips
shuffle/pack and those draws for a currently connected target. Sparse banks compact
after insertion and before swaps; the native loop uses live-file count, not the
pre-insertion sparse extent. Connected targets keep their memory layout. Unsupported family
and encrypted branches still schedule a successor without inventing success.

The [pack contract](../content/missions.md#scheduled-world-events) defines body 11,
mission-generation-v2/session-clock-v2 and host semantics. Old records decode
without scheduling or Lua. Their known interest date is preserved; a missing
restored-world generation phase starts 12 hours later under explicit Lua policy.
New worlds seed generation at current time. Native warm-up and other event kinds
remain omitted, so this is not full native population/RNG/event parity.

World candidates include computer/security effects, recipient mail, interleaved
callbacks, generated target Data, board, RNG, loan and queue. Host and FileBank
objects retain their addresses. Copiers continue to resolve the current memory
slot, including replacement metadata, as established in [their own recovery](file-copier.md).
Changing that binding to FileId would change native behavior and is not part of
this slice. Open board/file pages prepare their replacement rows before commit. Visibility
queries use the proposed board and rank rather than looking up a newly generated
ID in the still-live board.

Local macOS checks pass. mission-generation-contract compares 17 independent
initial/live/sparse-bank numeric/placement vectors and checks custom cadence/terms,
mail-before-generation rank changes, equal-date order/head mutation, strict prefix,
two-pass catch-up, late failures, permanent cancellation, stale commands, queue
migration and saved continuation. session-clock-contract checks default/custom
steps and late-declaration rollback. Record/storage/opening checks retain pure
legacy decoding and reject malformed or competing queue authorities.

The extended mission-journey-contract passes in 574.36 seconds. After actual paid
missions, default 12-hour and custom 30-minute rules add new jobs while the board
is already open. The existing row/details controls present their selected terms.
The saved full-record hash, new job and queue survive a fresh process without
storage writes, then each selected rule generates another job. The first saved
live default offer is ID 4, Pre-data-36179, 1500 credits; the custom offer is ID 4,
Lua-owned-brief-38435, 777 credits. These are deterministic synthetic-world checks,
not a native population/RNG comparison. Captures and disposable profiles remain
outside tracked files.

The existing recurring-interest-contract passes with the native one-second phase
shift per fast crossing. Board/file-page, copier, Desktop world and Frontend
restore/startup checks also pass. The Frontend fixtures now supply company token
resources and dense masks; known-world fixtures prepare their domain facts before
resource-free restoration checks. The normal macOS application target builds and
its dummy-driver launch/close smoke check writes no profiles/preferences.
Other OS execution, physical input, audible output and native full-world/visual
parity are outside this check.

## MS5b offer ageing

Read-only recovery at standalone baseline `6becc37` rechecked the exact project,
program, imported hash, language/base, analyzed state and saved Ghidra revision
listed above. Manager status/instances/doctor retain the same qualified-path
mismatch; exact-program MCP reads succeed. No annotations or native execution
were performed.

| Qualified function | Address | Observed contract |
| --- | --- | --- |
| NotificationEvent::ExpireOldStuff | 0x0816ca70 | First manage computer logs and Uplink news, then scan CompanyUplink's available missions at +0x188 backward from size minus one while index is positive. Copy Mission creation date at +0x160, add 0xa8c0 minutes and remove only if Date::Before(current world date). Schedule type 8 from the captured event date plus 0x2760 minutes. |
| NotificationEvent::ScheduleStartingEvents | 0x0816b5a0 | Supported type-2 generation, type-8 expiry and type-9 interest are inserted in that order at the current world date. Other native opening event kinds remain omitted. |
| Mission::~Mission deleting / nondeleting variants | 0x081057d0 / 0x081058e0 / 0x081059e0 | Release owned strings, optional payload, links/tree, date and base object. No remote DataBank deletion or assigned-player-list scan. |
| EventScheduler::ScheduleEvent / UpdateProcessEvents / Update | 0x08169de0 / 0x08169b70 / 0x08169ce0 | Rechecked equal-date order, complete strictly due prefix detachment and conditional second pass bounded to two. The MS5a clock alias also applies to expiry. |

Disassembly at 0x0816cc22..0x0816cc49 confirms the 43,200-minute addition and strict
Before comparison. Exactly 30 days survives. At 0x0816cc57..0x0816cc64 the callback
deletes the mission and removes the list entry. SUB ESI,1 at 0x0816cc71 and JNZ
at 0x0816cc74 return to 0x0816cbf0 only while the index is nonzero. This establishes
the first-entry exception rather than treating the decompiler's loop as an
accidental rendering. Empty and singleton lists are untouched. The default Lua
rule deliberately retains this behavior. Custom rules can remove the first entry.

The mixed native callback is split. Lua `org.hackerelite.base:missions.expire`
selects age/removal outcomes and the 10,080-minute cadence. C++
[MissionExpiry](../../src/game/mission_expiry.cpp) exposes immutable captured
available-offer IDs/dates and stages unique removals. It validates and publishes
surviving order, stable IDs and the shared world candidate. Source Data,
assigned jobs and nextMissionId survive expiry. The same event now runs
the [log and news passes](#type-8-log-and-news-housekeeping) before offers.
No new display text or Lua UI API is required.

The [authoring contract](../content/missions.md#offer-ageing-and-expiry) defines the
four captured-list hosts and two exports, mission-expiry-v1, base 0.134.0/runtime
v132. Body 12 adds only the typed offer-expiry event to the existing queue shape.
Body 11 still rejects this tag. Pure legacy decode never initializes expiry;
selected opening preparation fills only its missing event. New queues retain
supported type-2/8/9 order. A restored world lacking expiry starts at current time
plus one week under explicit default Lua migration policy, preserving known
generation/interest dates and insertion IDs. Known expiry dates do not reseed.

The C++ board already clears selection/details when its captured selected ID no
longer exists. World preflight prepares these rows against the candidate before
publication. A failed expiry/cadence call retires its owner and rolls back earlier
mail/generation changes as well as removals; the preceding clock step remains a
separate committed operation. No failure falls back to the default provider.

Local macOS checks pass. mission-expiry-contract covers exact age equality and
one-second crossing, empty/singleton lists, custom first-entry removal and no-op
rules, immutable indices, duplicate/assigned-ID rejection, invalid declarations,
module-load hosts, budgets, cancellation and no fallback. Equal-date mail,
generation, expiry and interest share a checked candidate; expiry/cadence errors
roll back earlier effects. Default and seven-second custom cadence each cross two
boundaries with uninterrupted and separate-process execution. Complete canonical
records match after normalizing only the storage generation changed by explicit
saves. Reopen also compares exact saved bytes before dispatch and performs no
reseed or storage write.

mission-board-page-contract checks a five-second custom rule with the board
already open. Pause retains the queue/world. Successful expiry clears the selected
row/details, leaves the protected first offer/assigned jobs/cash intact and rejects
stale Accept. A late rule failure preserves the old view and whole world, reports
once and does not retry. These use the existing C++ board without a UI API change.
The independent record CLI and storage CLI matrices pass 10 and 9 cases;
company-world, mission-generation, session-record, session-opening,
session-interest, recurring-interest and desktop-world contracts also pass.
Changed Python/JSON syntax, manifest counts, local documentation targets and diff
checks pass. The normal macOS application builds with the staged expiry module;
a disposable synthetic-resource dummy-driver launch/close writes no profile or
preferences. The MS5a paid journey was not repeated. No other OS execution,
physical input, audible output or full native-world/visual parity is established.

### Type-8 log and news housekeeping

On pinned Linux x86 revision `1792877132011:57ded7a6:3`, `ExpireOldStuff` at
`0x0816ca70` invokes `Computer::ManageOldLogs` at `0x0810a9e0` for each
computer. That routine examines the visible array at computer offset
`+0x11c`. It adds `0xe100` minutes to each visible date and removes the
visible and original slots when that date is strictly before the current
world date. It then moves surviving visible rows and their paired originals
into the holes in array order, shrinking both arrays to the remaining rows.
`CheckForSecurityBreaches` at `0x0810aec0` and `LogBank::Save` at
`0x0811bbb0` confirm the array roles.

The parent next scans Uplink news backward through index one. It adds
`0xa8c0` minutes to each story's date and uses the same strict comparison.
Index zero survives. The existing offer scan follows, then the successor
uses the event's stored date plus `0x2760` minutes. None of these operations
draws RNG.

The [selected expiry rule](../content/missions.md#type-8-housekeeping)
now requests both cutoffs in the existing scheduled transaction. Tests cover
the exact age limit, visible/original date disagreements, compaction, and
default and replacement retention across two saved boundaries. The same
news reader shows the two outcomes using the committed archive. The
[retail opening replay](session-start-date.md#matched-retail-housekeeping-replay)
compares five housekeeping callbacks on captured board, news and log dates.

## MS6a assigned-mission failure

Read-only recovery at standalone baseline `1070f7e` uses the same exact project,
program/hash, language/base, analyzed flag and saved Ghidra revision above.
Manager status/instances/doctor were rechecked; only doctor's known basename
versus qualified-program mismatch remains. Exact-program metadata and function
reads succeed. No annotation or native execution was performed.

| Qualified function | Address | Observed contract |
| --- | --- | --- |
| MissionInterface::AbandonClick | 0x0807c890 | First click replaces Abandon with ! ABANDON !. Second click looks up the captured assigned-list index and compares the mission pointer. A match calls MissionFailed with You abandoned the mission., deletes the object and removes its list entry. A stale capture applies no failure. The local pane closes after the second click. |
| MissionGenerator::MissionFailed | 0x0812f100 | Calls player ChangeUplinkScore with minus twice difficulty before constructing failure mail. Ordinary mail goes to PLAYER, From is mission employer +0x20, subject Mission FAILED, body uses description +0xe0 and the supplied reason. It does not remove the assignment. Type 20 has a separate fine/legal branch. |
| Rating::ChangeUplinkScore | 0x08166e00 | Ignore zero changes. For negative changes, return immediately when current rank is below 3; otherwise add and floor score at 2. Recompute rank from the recovered thresholds. Rank messages follow actual rank change; promotion/Skilled-information branches remain reachable with differing saved score/rank facts. Demotion leaves historical credit unchanged. |
| Mission::SetEmployer / SetContact | 0x08105500 / 0x081053f0 | Employer is a raw company name at +0x20, independent of the raw person contact at +0x60. Failure's sender therefore differs from the contact mailbox used by completion replies. |
| MissionGenerator::MissionCompleted | 0x0812f480 | Rechecked completion sender from the processing Person, payment/status branches, rating order and success cue. The existing completion order is retained when sharing the Lua rating helper. |
| Agent::CheckMissionDueDates | 0x08100be0 | Fail/remove strictly overdue nonnull due dates, with a separate fine branch. No ordinary named-file deadline is introduced by abandonment. |

The backend maps to selected world.mail.process(abandon), world-mail-v4 under
base 0.135.0/runtime v133. Lua owns the penalty, rating thresholds/guards/messages
and failure narrative. The shared change_uplink helper retains completion behavior
without a second rating policy. C++ captures one assigned ID, canonical company
name/mailbox facts, current scores/economy and publication bounds. Three new
hosts expose failure removal, raw employer name and the captured description
reference; [the pack contract](../content/mission-contact.md#assigned-mission-failure-preparation)
defines their scopes and outcomes. No new export, required provider state or
record field is added; body 12 and 21 behaviors/46 exports remain current.

Standalone missions do not yet store a separate raw employer field. Current
ordinary generated jobs use the canonical company mailbox/name relationship;
C++ copies that fact into the failure input. The default Lua initialized-world
adapter supplies Uplink for internal@Uplink.net. Other unknown relationships are
explicitly unsupported, rather than inferred from translated captions. The raw
sender is separate from the producer-authorized displayed employer reference.
The shared native rating helper now preserves signed-int32 score wrapping before
its floor/rank query, including an overflow-induced promotion and credit update.
The one-level reply-reference restriction still rejects nested text.
[The rating recovery](gateway-seizure.md#escape-rating-and-mail-order) records
the common setters; this does not change failure's rating-before-employer order.

SessionMail requires exactly the captured failed ID, without completion/link-hide
operations. Its move-only SessionMailSend candidate reuses checked mail/lifecycle
publication with outcome MissionAbandoned. The complete captured world is checked
again, excluding only the save generation. Failure sends mail and removes the
assignment once while preserving Data, available offers, nextMissionId, links,
queues, drafts/old claims and RNG. Custom rules may change score, payment/log and
mail consequences through the same hosts. Unsupported/erroring rules retire the
owner without fallback. This backend does not connect the pane; MS6b owns that
confirmation, notification preflight, close and retry workflow.

Local macOS world-mail-contract, session-mail-contract and base-catalog-contract
pass. Thirteen independent failure vectors check protected ranks, zero change,
score floor, unchanged-rank penalties, high difficulty, large int32 scores and
rating-notice order, including promotion/Skilled branches from differing saved
facts. Default and translated ordinary-company cases distinguish raw employer
sender from the contact and displayed caption. The session contract also checks
middle-assignment removal with an available offer retained, dropped/stale/repeated
commands, default/custom save/reopen, prior claims against a new same-description
assignment, late provider errors/no fallback, invalid removals, omitted outcomes,
budgets, owner retirement/cancellation, unknown employer, signed score wrapping and
inbox/message-ID exhaustion. The custom rule applies half the default penalty
and a 17-credit payment/log, retained on reopen. Existing recipient, completion,
routing, queue and document-mail regressions pass with the shared owner/helper.
Python/JSON syntax, manifest counts, local documentation targets and diff checks
pass. This is backend evidence; it does not prove the unconnected Abandon UI,
physical input/audio, fresh-process UI presentation, other OS execution or full
native gameplay parity. MS6b retains the actual controller/restart acceptance.

## MS6b abandonment controller

At standalone baseline `ca2e76d`, fresh exact-program reads of
MissionInterface::AbandonClick 0x0807c890 and Update 0x0807b9e0 retain the binary
identity and saved Ghidra revision above. Abandon's first release changes only the
caption. The second compares the captured assigned-list entry with the mission
pointer, invokes failure and destroys/removes only a match, then selects local
screen zero. Update closes a changed indexed pointer only after more than one
whole second. Existing C++ identity polling/reveal timing remains unchanged.

LocalInterface::RunScreen 0x08079ad0 was additionally read through that caller.
It retires the old local screen, moves the HUD selector, and case zero requests
sounds/close.wav through SgPlaySound. MissionFailed has no success cue. HUD's
subsequent new-mail arrivals retain their independent cue contract. The default
close cue therefore precedes the notification-arrival requests in standalone
publication. No native execution or Ghidra mutation was performed.

[MissionPane](../../src/ui/mission_pane.cpp) keeps confirmation and the captured
index/ID in C++. The second release emits a checked request to
[Desktop](../../src/app/desktop.cpp), which prepares the selected failure outcome,
notification controls/pixels and local close cue before commit. A scoped button
replacement retains the previous pane on preparation failure. Successful commit
retires it, clears selection and publishes the notification/cue candidates. A
stale selection closes without penalizing another assignment. Pause retains its
normal modal input block; confirmation, layout, navigation and audio stay in C++.

The [public contract](../content/mission-contact.md#abandon-confirmation-and-publication)
uses existing world-mail-v4, desktop.mission.abandon/abandon.confirm and generic
action-failure catalogs. The obsolete unavailable title/body entries are removed.
Base 0.135.0/runtime v133, 21 behaviors/46 exports, null schemas and body 12 are
unchanged. The existing Finance, Status and MailReader present the selected game
consequences; no save or new UI scripting operation is added.

Local macOS mission-pane-contract and desktop-world-contract pass in 22.72 and
38.72 seconds. The owning controller check uses actual HUD/Mission releases to
verify first-click isolation, Close/reopen cancellation, both pause-modal blocks,
confirmed stale-index retirement, provider error/unsupported rollback, and a
notification registration conflict repaired before explicit retry. Successful
failure preserves draft/claims, target Data/display, available offers, saved
queue and RNG, removes the assignment/pane once and publishes close plus two
new-mail cues without success. Existing geometry/reveal/scroll/translated/reply
and pane-replacement checks remain.

Default score 6 becomes 4; the selected custom rule makes it 5 and adds 17 credits
with a log. Both show Beginner in Status, 3000/3017 credits in Finance and employer
failure text in MailReader. Explicit saves precede separate default/custom
processes, which compare the entire encoded world before frames, show those same
existing views and leave all profile bytes/timestamps intact. These are synthetic
world/resource checks. No native full-flow/visual parity, physical input, audible
output or other OS execution is established.

The normal macOS application target also builds with the current staged base
manifest/scripts/catalog. Its disposable synthetic-resource dummy-driver
launch/close passes without profile or preference writes. Changed Python/JSON
syntax, local documentation targets/new anchors and diff checks pass. No broader
journey or unrelated subsystem suite was repeated.

## MS7a1 Contact fact storage

At standalone baseline `ff8f126`, fresh project/program metadata verifies the same
exact /Linux/uplink.bin.x86 identity, imported hash, x86/gcc/base, 6,710 functions,
analyzed flag and saved revision listed above. Exact-program reads remain
available despite the manager's previously recorded qualified-path mismatch.
No native execution, Ghidra annotation or repair was performed.

| Qualified function | Address | Observed contract |
| --- | --- | --- |
| Mission::SetPayment | 0x081040e0 | Set current payment at +0x2c4. Parameter maximum=-1 copies current payment to maximum +0x2c8; other maximum values are stored independently. |
| Mission::Mission / Save | 0x08105ae0 / 0x081044b0 | Constructor clears the three information pointers and maximum/payment status. Save writes WhySoMuchMoney +0x10, HowSecure +0x14, WhoIsTheTarget +0x18, maximum +0x2c8 and payment status +0x2cc, independently of Contact's view instance. |
| ContactScreenInterface::SetMission | 0x080950d0 | Capture opening payment/status, clear money/upfront attempt flags, fetch the actual player's criminal record and Convictions field. Missing record/field asserts. Count newline bytes; rank equal to mission minimum plus a positive count exposes only refusal/exit. |
| RecordGenerator::GetCriminal | 0x08152800 | Look up Global Criminal Database and the player's record by registered handle when given PLAYER. Neither a missing bank nor missing record is a clean-record value. |
| ScriptLibrary::Script33 / RecordGenerator::GenerateRecords_Player | 0x08060ea0 / 0x08153720 | Successful registration sets the handle/account, creates the player records, then grants Registered rank/welcome/starter mission. The generated criminal record explicitly contains Convictions=None. It is not an empty optional inferred by Contact or GeneratePlayer. |
| MissionGenerator::Generate_StealSingleFile | 0x0813cfb0 | Supply maximum by truncating double payment*1.1, and supply the sensitive-data money explanation only above difficulty 3. Other optional answers retain the constructor's nulls. |
| ContactScreenInterface::AskQuestion | 0x08094380 | Read the three optional answers or apply their distinct fallback branches. Money/upfront requests mutate live mission payment/status; explicit refusal restores the opening snapshot when the offer exists. More-money draws can precede the maximum-zero/equality check, and upfront variants share one attempt flag. |
| ContactScreenInterface::Remove / destructor | 0x08093e70 / 0x08094f50 | Retire controls/container state without the explicit-refusal restoration. Original terms/attempt flags belong to one Contact lifetime, not the saved mission fields. |

The new [record contract](../content/npc.md#contact-and-criminal-record-storage)
maps only durable facts. C++ SessionMissionContact retains the signed ceiling and
optional producer-authorized answers under each assigned/offered mission.
SessionState retains optional raw playerConvictions independently of captions.
Body 13 requires their keys while permitting explicit unknown nulls. Known empty
and native absent answers differ from unknown entire facts. Player record bytes,
including newline/CR, remain unchanged; C++ does not count convictions or choose
eligibility. The 32,768-byte string limit is a standalone storage bound.

Bodies 1..12 leave these domains unknown during pure decode. No price formula,
empty history, None field, default answer, RNG draw, script activation or write is
introduced by conversion. Current generators/initializers still leave the facts
unknown. MS7a2 must supply selected data and MS7a3 must implement rules around
checked C++ negotiation state. The API/runtime/base provider selection and null
state schemas are unchanged; no second active policy or Lua UI controller is added.

Local macOS verification builds session-record-contract, both session probes,
pack-probe, session-opening-contract, access-code-contract and
mission-board-contract. The six selected CTests pass:

```sh
ctest --preset dev -R '^(session-record-contract|session-record-probe|session-storage-probe|session-opening-contract|access-code-contract|mission-board-contract)$' --output-on-failure
```

The record assertions cover offered/assigned signed ceilings, optional owned
answers, known-empty distinctions, raw Unicode/CR/LF, malformed fields/references,
strict body versions and pure legacy conversion. The independent record-probe
matrix passes 11 cases; storage passes nine. No new rule extension point exists
in this slice, so custom fact production remains MS7a2 work.

Because SessionState layout and the save body changed, hacker-elite and
mission-pane-contract also rebuild, and the named mission-pane CTest passes.
Existing default/custom abandonment records and UI outcomes survive fresh
processes under body 13. The normal app's staged-pack dummy-driver login/close
smoke passes with disposable synthetic resources and existing empty profile and
preference directories, without writing either directory. An initial invocation
omitted those directories and correctly failed settings/roster reads; correcting
the harness required no product change. Changed Python syntax, local documentation
links/new anchors and diff checks pass. No native execution, physical input,
audible output or full Contact/gameplay parity is established.

## MS7a2 selected Contact facts

At standalone baseline `c3c9063`, manager status/instances/doctor and fresh
exact-program MCP reads reconfirm project Uplink, /Linux/uplink.bin.x86,
x86/gcc/base, imported SHA-256, analyzed flag, 6,710 functions and saved revision
`1792877132011:770c9b27:3`. Doctor still reports the basename/qualified-path
mismatch; exact-path reads work. No native execution or annotation was performed.

GenerateRecords_Player `0x08153720` explicitly stores Convictions=None. Its
registered-player trigger and Script33 starter construction were recovered in
MS7a1. Fresh call-site inspection at `0x080614a2` confirms SetPayment(0,-1).
SetPayment `0x081040e0` copies current payment for that sentinel. Mission's
constructor leaves the three optional information strings absent.

Fresh Generate_StealSingleFile `0x0813cfb0` and the call at `0x0813d701` establish
FILD of the signed payment, FMUL of the binary64 constant at `0x081b29c8`, then
FISTP under round-toward-zero. There is no intermediate binary64 result store.
The constant's eight bytes are `9a9999999999f13f`, or binary64 1.1. The recovered
extended-math mechanism preserves that evaluation. Difficulty greater than 3
sets WhySoMuchMoney to "The files contain sensitive data."; target/security
information retain the constructor's absent values. No additional RNG draw is
involved in these facts.

The [fact-preparation API](../content/mission-contact.md#contact-fact-preparation) maps this
game policy to selected `org.hackerelite.base:missions.contact-facts`, exports
mission/convictions and mission-contact-facts-v1. The default Lua module selects
the starter by its producer/key and otherwise derives supported type-1 terms.
The information caption is catalog ID `missions.theft.money_reason`. C++ owns
copied reads, typed candidate fields, owned-answer validation, invocation scopes
and atomic return/publication. It does not choose prices, information, record
data or native fallback answers.

The provider fills only unknown domains, assigned missions then offers in stored
order. Known empty records, known zero ceilings and present empty answers remain
known. A false mission result with no declaration explicitly leaves unsupported
facts unknown; malformed/partial/failed output does not fall back. The default
None value for missing older standalone records is selected migration policy for
the delivered mechanics, not native evidence about arbitrary missing criminal
records. Retail saves and criminal-record mutation remain unsupported.

New-world creation prepares starter/registration facts. Opening prepares missing
restored facts in memory; inspection/decoding still runs no Lua and writes
nothing. Initial/live generation prepares facts inside its complete file/offer
candidate, with no partial Data/ID/RNG publication after a fact failure. Known
saved values survive changed providers and ordinary save/reload. Base 0.136.0,
runtime v134, 22 behaviors/48 exports record the new provider/bindings; all
provider-state schemas remain null and body 13 is unchanged. Eligibility,
negotiation and the Contact controller remain MS7a3/MS7b.

Local macOS builds and all eight selected CTests pass:

```sh
cmake --build --preset dev --target mission-contact-facts-contract mission-generation-contract session-creation-contract session-record-contract session-opening-contract hacker-elite-session-probe hacker-elite-session-storage-probe gameplay-pack-contract base-catalog-contract
ctest --preset dev -R '^(mission-contact-facts-contract|mission-generation-contract|session-creation-contract|session-record-contract|session-record-probe|session-opening-contract|gameplay-pack-contract|base-catalog-contract)$' --output-on-failure
```

The new owner checks 52 independent signed-payment/difficulty vectors, native
starter/record/answer facts, custom negative ceiling/raw record/owned formatted
answers and present-empty answers. It checks unsupported outcomes, invalid
declarations, duplicate/partial output, invalid references, overlong records,
wrong return types, module/late/budget failures, stale numeric handles,
cancellation, unchanged input and known-empty preservation. A known custom world
survives a fresh process and broken replacement script without activation or
storage writes. Initial/live generation failures after file/offer creation roll
back Data, IDs, RNG and earlier staged mail/interest; a failed live owner cannot
retry implicitly. Existing generation vectors now include independently derived
ceilings and unchanged RNG. Pure legacy record inspection still leaves facts
unknown; the 11-case record CLI matrix passes.

Initial test failures exposed missing onboarding fixture setup and legacy
expectations that compared unknown facts with new initialized values. Corrected
fixtures retain those distinctions; the failed checks pass after correction.
Later checks reran only the changed Contact/generation owners. Exact dependency
pins in 84 other test files advance with base 0.136.0; their contents otherwise
match the prior revision. No unrelated subsystem suites were run.

The normal app also builds. Its staged manifest is 0.136.0 and the new module
matches source bytes. A synthetic-resource dummy-driver login/close smoke passes
with disposable empty profile/preferences directories and no writes. Changed
Python/JSON syntax, documentation links/new anchors and diff checks pass. These
checks do not establish native execution, physical input, audible output, Contact
UI or complete mission gameplay parity.

## MS7a3 Contact eligibility and negotiation

At standalone baseline `3ca23b5`, fresh manager status/instances/doctor and
exact-program MCP metadata verify the pinned Uplink project and
/Linux/uplink.bin.x86, x86/gcc/base, imported SHA-256 and saved revision
`1792877132011:770c9b27:3`. Doctor retains its basename/qualified-path mismatch;
exact-path reads succeed. This recovery performs no native execution, annotation
or repair.

Fresh BBSScreenInterface::ContactClick `0x0808b580` checks the selected available
mission and configured Contact screen, excludes type-6 PLAYER employers, then
rejects rank below the mission minimum. It opens screen 14, selects mission type
1 and calls SetMission `0x080950d0`. That method captures original payment/status,
resets separate money/upfront attempt flags, requires the actual criminal record
and Convictions field, and counts newline bytes. Exactly-minimum rank with at
least one newline permits only question 7. Higher rank passes; literal None,
empty, CR or conviction words without LF do not independently cause refusal.

Fresh AskQuestion `0x08094380` confirms all eight branches:

- Questions 0/1 use stored optional information or distinct standard/undisclosed
  responses. Question 2 uses explicit security information alone, otherwise
  difficulty buckets 0..1, 2..3, 4..5, 6..7, 8..9 and 10..20. Difficulties 5/6
  add the possible Proxy/Firewall line; 7..20 add the certain line. Other native
  difficulty values abort. Standalone reports unsupported instead.
- More-money threshold is `(rank-3-acceptRating)*30+90`, half upfront
  `(rank-7)*10+100`, all upfront `(rank-10)*10+100`. Threshold <=0 rejects without
  a draw; >=100 succeeds without a draw; intermediate draws succeed inclusively
  when RandomNumber(100) <= threshold. NumberGenerator::RandomNumber
  `0x08143e80` scales rand and clamps into 0..n-1, establishing 0..99 here. The
  standalone portable RNG is distinct from native libc; checks preserve branch,
  draw count/order and comparison semantics, not native seeded sequences.
- More money draws before testing maximum zero/current equality. A distinct
  nonzero maximum replaces current payment, even if lower. Both rejected and
  accepted requests consume their attempt. Half/all upfront share one flag;
  successful requests set status 1/2 without an only-upgrade restriction.
- Agreement calls Agent::GiveMission `0x08101cf0` and removes the same live offer
  without rerunning automatic-Accept rating policy. GiveMission appends the same
  mission, pays signed payment/2 or full payment by status, and grants links/codes.
  The [shared advance mapping](mission-board.md#automatic-admission) now composes
  selected wrapped money/logs and fine consequences before link/code grants.
- Explicit refusal restores the opening payment/status only when the offer still
  exists. Missing offers respond unavailable before other branches, without RNG;
  refusal safely exits without dereferencing the removed mission. Remove
  `0x08093e70` and destructor `0x08094f50` contain no corresponding restoration.
  The standalone interruption operation maps to that retirement behavior. Actual
  input/navigation/reveal paths remain the controller slice's responsibility.

BBSScreenInterface::ClickBBSButton `0x0808c060` obtains the public caption through
Mission::GetDetails `0x081042a0`, which returns the stored +4 string. Negotiation
mutates payment/status, not that string or the maximum/information fields.
Standalone therefore retains the existing public/details recipes when terms
change instead of inventing a dynamic public-caption rewrite.

The [API contract](../content/mission-contact.md#contact-eligibility-and-negotiation) maps
decisions to selected `org.hackerelite.base:missions.contact`, exports
eligible/question and mission-contact-v1. Lua chooses eligibility, answer/fallback
narrative, conditional RNG, payment/status/attempt outcomes and agreement/refusal
effects. Eighteen catalog IDs under missions.contact preserve the recovered
responses, with a named payment argument for the negotiated amount. Stored
answers retain their own producer. New commands use fresh VMs; scripts do not
hold canonical attempt flags or original terms in locals.

C++ GameSession owns one captured ID, opening terms, eligibility, attempt flags
and conversation epoch, bound to session/access identity. Prepared changes own
the complete candidate world and replies for future UI preflight. Publication
checks the full record and ignores only an intervening save-generation advance.
Every committed command advances the conversation epoch, including information
or unavailable responses. Dropped/stale/cancelled preparations publish nothing.
Shared assignMissionOffer handles same-ID transfer, bounds, account/log and link
grants for both automatic Accept and Contact; each trigger still has its selected
game policy. FileBank addresses remain stable at commit.

Authentication revocation, disconnect, interruption, reset and new publication
retire the standalone context without restoration. Explicit refusal runs selected
policy and closes only after checked publication. Saved partial payment/status
and RNG persist in body 13; no active chat, attempt flag, original snapshot or VM
resumes on reload. Base 0.137.0/runtime v135 declares 23 behaviors/50 exports, all
state schemas null. The Contact controller and its screen/input/timing mapping
remain MS7b; no UX host or user-facing Contact flow is enabled by this slice.

Local macOS builds and all five selected CTests pass. The owning selection is:

```sh
cmake --build --preset dev --target mission-contact-contract mission-board-contract mission-contact-facts-contract session-opening-contract
ctest --preset dev -R '^(mission-contact-contract|mission-board-contract|mission-contact-facts-contract|session-opening-contract)$' --output-on-failure
```

The shared assignment extraction also justifies building/running
mission-board-page-contract. The application builds to check the changed
GameSession layout and staged module/manifest. Failed/changed checks rerun
individually; unaffected passing owners are not repeated.

The Contact check covers 600 independently computed conditional probability/RNG
vectors, including inclusive boundary draws, no-draw branches, zero/equal/lower
ceilings, consumed rejected requests and shared upfront attempts. It covers
minimum/newline/unknown-record cases, maximum-size raw fields within the default
budget, every security bucket/continuation, explicit empty information, custom
terms/text/eligibility, fresh VM locals and a custom 17-credit agreement payment.
Invalid outcomes/statuses/text/flows, duplicate terms/payments, reply limits,
module/late/budget failures and invalid feature/signature/schema declarations
retire the owner without fallback.

Runtime assertions cover dropped start/question preparations, stale parallel
answers, intervening save-generation advance, changed-world/reopened-context
rejection, cancellation before start/question commit, missing facts, criminal
refusal, expiry/removal while chatting, disconnect and failed live providers.
Account-capacity failure preserves the live world and permits explicit repair/
retry. Agreements preserve IDs, other offers, links and monotonic next ID,
bypassing both high automatic-accept ratings and Contact-only acceptance.
Default half/full payments retain native completion totals, including 101 paying
50+50 under half upfront. Duplicate agreement cannot pay twice. Refusal restores
opening terms; interruption/reopening preserves terms and resets attempts,
including full-to-half status replacement in a later conversation. A fresh
process restores the complete negotiated record without chat or storage writes,
then continues under the selected replacement policy.

The initial Contact fixture used generation 1 before its first save; storage
correctly rejected it. Corrected generation-0 setup passes. The restricted VM
removes string.find, so default eligibility scans bytes in Lua. Its explicit
one-million-instruction provider budget covers the 32,768-byte edge; no VM library
or host was added for this predicate. Other exact base-version
pins advance in 85 fixture files; their contents otherwise match the prior
revision. No unrelated suites or other platforms were run.

The normal staged app uses base 0.137.0 with source-matching mission_contact.lua.
Its synthetic-resource dummy-driver login/close smoke passes with disposable
profile/preferences directories and no writes. Python/JSON syntax, local links/
anchors and complete diff checks pass. These tests do not establish native seeded
execution, Contact UI/input/timing, physical input, audible output or full mission
gameplay parity.

## MS7b Contact controller

Standalone baseline `00c765f`. Fresh read-only MCP checks confirm project Uplink,
exact program `/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base 0x08048000,
6,710 functions, analyzed true and imported SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Final function reads report revision `1792877132011:770c9b27:4`, unsaved false.
The manager's known basename/qualified-path doctor mismatch persists; exact-path
MCP reads work. No native execution or annotation changes are part of this slice.

| Qualified function | Address | Recovered presentation contract |
| --- | --- | --- |
| ContactScreenInterface::Create | 0x08094b70 | Header at 20,30,405,15; transcript border at 20,45,405,220; fourteen text controls at 22,50+15*i,400,15. Adds System, then the player. Mission mode creates no text-input/post control. |
| ContactScreenInterface::AddUser | 0x08094a40 | System queues channel/version/online/space. Other users queue User '%s' has entered the conference. |
| ContactScreenInterface::PutMessage | 0x08094260 | Actor zero appends plain text; other actors prepend their name and ' : '. The queue owns its copy. LList<char*>::PutData at 0x08055eb0 forwards to PutDataAtEnd. |
| ContactScreenInterface::SetMission | 0x080950d0 | Adds Anonymous, space, the prefixed greeting or criminal-refusal first line, then an unprefixed continuation. Normal choices are indices 0..7; criminal refusal exposes only index 7, OK, Fine. |
| ContactScreenInterface::Update / WaitingCallback | 0x08093bd0 / 0x08094020 | When not waiting, copies rows 1..13 into 0..12, retains the old bottom caption, starts one bottom-row caption change for strlen*5 ms and removes the first queued message. Completion clears waiting. |
| ContactScreenInterface::AddQuestion | 0x08094040 | First five icons at x20, y300+20*i, labels x35. Other icons x230, y200+20*i, labels x245. Icons 16x16, labels 185x15. Uses the three menuscreenoption textures and Click to ask this question tooltip. |
| ContactScreenInterface::QuestionClick / QuestionDraw | 0x08094e10 / 0x08094e60 | Queues the clicked caption as the player, then invokes AskQuestion. No waiting gate blocks input during reveal. Label draw forwards to textbutton_draw. |
| ContactScreenInterface::MessageDraw / BorderDraw | 0x08094ea0 / 0x08094f20 | MessageDraw sets grey but calls clear_draw, which resets color to theme Background. BorderDraw sets white before border_draw. |
| clear_draw / border_draw / textbutton_draw / text_draw | 0x08052ae0 / 0x080529a0 / 0x080554b0 / 0x08054f10 | Background fill, width/height-minus-one border, TextBorder outline for hover/press, DefaultText at x+10/baseline y+10 with wrapping and bounds clipping. |
| ContactScreenInterface::ReturnKeyPressed / PostClick | 0x08094df0 / 0x08094d90 | Return calls PostClick, which has no effect without contact_typehere. Mission mode supplies no such control. |
| RemoteInterfaceScreen::EscapeKeyPressed | 0x080af290 | Inherited no-op. Contact has no Escape refusal/navigation override. |
| BBSScreenInterface::ContactClick / Create | 0x0808b580 / 0x0808b000 | Rejected contact reveals the existing native rating/specific-instructions response in bbs_details. Returning to a newly created board resets offset to zero and selection to -1. |
| ContactScreenInterface::Remove / destructor | 0x08093e70 / 0x08094f50 | Retires controls, queued strings and presentation state without restoring mission terms. Explicit refusal remains the separate AskQuestion branch recovered above. |

MissionContactPage owns native geometry, introduction/speaker formatting, the
FIFO, grapheme-safe CaptionReveal and weak control callbacks. It uses the existing
ClippedText remote painter, including x+10 text placement. It keeps one pending
line active and starts another on a later update. Choice input during a reveal
queues more lines. Enter and Escape neither submit text nor leave the page.
Fresh exact-program reads on 2026-11-16 reverified AddQuestion, QuestionDraw,
textbutton_draw and imagebutton_draw at the addresses above, retaining revision
1792877132011:770c9b27:4, unsaved false. Each icon and label sets its own scissor;
icons use opaque image drawing, and labels clear to Background with a TextBorder
outline on hover/press. The C++ renderer now follows those boundaries and restores
its caller's clip. Previously the last caption's clip hid icons and most borders.
The Contact UI pixel regression covers all eight icons, both columns' hover/press
states and full label borders with zero-alpha synthetic bitmaps, so blending or
clipping cannot pass as the native opaque draw. No game-rule contract changes.
The original-term snapshot, attempts, eligible ID and negotiation RNG remain in
GameSession's existing Contact runtime; no duplicate game policy moves into UI.
The mission diagnostic channel records selected-provider eligibility and question
inputs, reply IDs, proposed terms and bounded RNG draws separately from published
session effects. It reads existing results without adding a second policy or
draw. Focused checks compare logging off/on replies, terms and RNG, exercise
publication rejection, and reject private history or Lua-error text in output.

Desktop captures the board's selected stable ID, prepares eligibility and
constructs/preflights the complete page before publishing the start. Nonterminal
answer text is fully prepared before commit. Agreement/refusal prepare both the
replacement board and affected notifications before publishing the candidate.
The page binds session revision, access epoch, route, conversation epoch and
control ownership. Reopening the same ID cannot validate an old owner. Failed
construction never interrupts an uncommitted start; retiring a started page
interrupts only its captured live context, including while its controls are
temporarily detached by replacement.

Render/control/notification failure preserves the world and live context for an
explicit retry. Provider failure retires the failed conversation to the board,
preserving accepted terms without a default retry. Failure to prepare that board
still reports the error and leaves the failed owner inert. Explicit refusal runs
selected restoration, while disconnect and page interruption preserve negotiated
terms. Removed offers receive the native unavailable response and can close
safely. Starts rejected by selected eligibility retain the board; insufficient
rating/denied reveal the native details caption, unsupported uses the existing
standalone unavailable notice. Unsupported/denied answers with no authored reply
receive explicit standalone feedback. The supported family remains type-1
named-file missions; the native type-6 PLAYER restriction is recovered, not
enabled by displaying its denial text.

Twenty-eight UI keys under remote.contact.* and mission.board.ui.contact.* own
the header, entry/speaker formatting, choices, introductions, unavailable and
rejected-start feedback. The two empty/space keys retain distinct queue entries.
ICU entry formatting escapes literal apostrophes. C++ resolves these catalogs;
game replies retain their producer-authorized SessionText and missions.contact.*
recipes. The obsolete Accept/Contact-not-implemented notice now describes an
unsupported mission. Base 0.138.0 changes text only; runtime v135, 23 behaviors/
50 exports, null state schemas and record body 13 remain. No implicit save, Lua
UI host, transcript serialization or changed gameplay extension point is added.

The local macOS application and affected contract targets build. Selected checks:

```sh
cmake --build --preset dev --target hacker-elite mission-contact-page-contract mission-board-page-contract mission-contact-contract
ctest --preset dev -R '^(mission-contact-page-contract|mission-board-page-contract|mission-contact-contract)$' --output-on-failure
```

The new controller driver covers default/custom agreement, choices during the
greeting, five-ms byte cadence with complete UTF-8 prefixes, fourteen-row FIFO
eviction, security continuation prefixes, criminal-refusal-only choice, inert
keys, selected rejected starts, removed offers, explicit refusal, disconnect,
failed entry/reply/provider/notification preparation and repair/retry without
consuming a failed request. Returning to the board has no stale selected offer.
Default half-upfront payment and a custom 17-credit payment update HUD/balance
once. Fresh subprocesses restore the entire expected world without an active
chat or writes, then display negotiated payment/balance in Mission/Finance UI.

The initial generated-offer fixture reused a multiline tutorial description;
the board correctly rejected it. It now uses the generated one-line recipe.
The initial Finance restart observation remained paused; Finance correctly polls
only at positive speed. The driver briefly resumes that presentation poll,
restores speed and compares the complete record. These fixture fixes required
no board/Finance behavior changes. Exact base-version pins advance in the
existing fixtures, without other policy changes.

The same controller matrix also passes on macOS with retail resources selected
by HE_CONTACT_UI_RETAIL_ROOT and HE_CONTACT_UI_RETAIL_LAYOUT=windows-linux. This
loads the local GOG archives/fonts into the standalone SDL application; it never
executes the Linux retail program. Default/custom framebuffer captures were
inspected with real retail text/bitmaps for header, transcript, border and choice
placement. Synthetic glyph fixtures separately exercise failure and Unicode
paths. Retail inputs/captures remain outside tracked files.

Fixed native row/choice bounds clip longer translations through the existing
painter; this does not establish a general localized reflow layout. Automated
SDL events do not prove physical input, audible output, native seeded execution,
pixel equality or a complete native mission lifecycle. No other-OS or hosted
checks were run.

### Further-family prerequisites after MS8b3

Read-only exact-path function recovery retains the project/program/hash above,
revision 1792877132011:770c9b27:4, unsaved false. The named-file theft path can
remain separate from ALL: MissionGenerator::IsMissionComplete_StealFile
0x081323e0 dispatches the marker to IsMissionComplete_StealAllFiles 0x08131cb0,
which scans the specified delivery computer's bank using title prefixes, indices,
encryption and accumulated size rather than the mail attachment. Its partial
payment branches are now recovered and implemented as a selected read-only
query in [ALL theft evidence](all-file-theft.md). Live objective/claim publication
remains gated.

ConsequenceGenerator::MissionCompleted_StealFile 0x081226f0 returns for a named
file. For ALL it calls NewsGenerator::AllFilesStolen 0x08142090, then creates a
tracing mission unconditionally for the player; other actors use the native
RandomNumber(100)<30 branch. The wrapper at 0x08134cc0 resolves the first attached
location and calls MissionGenerator::Generate_TraceHacker(Computer*,Person*)
0x081343b0. That generator creates type 6 with the hacker identity and compromised
computer, adds a level-3 account/code for a type-2 system, and sets NPC priority
when the hacker is the player before CompanyUplink::CreateMission.

These dependency findings justify keeping live ALL gated after encrypted named-file
support. The delivery predicate and payment arithmetic are implemented separately.
Complete news publication and trace failure contracts,
additional mission fields, account/code publication and NPC-priority consumers
remain to be recovered and implemented. The read-only predicate does not enable
tracing/news publication. Lua owns their choices/outcomes; C++ must validate typed
identities, storage and atomic cross-owner publication. The broader MS8/MS9 rows
remain open.


## Frame-user claims

Read-only recovery in `/Users/alex/Uplink.gpr`, `/Linux/uplink.bin.x86`, used
the pinned Linux x86 hash and saved revision `1792877132011:57ded7a6:3`.

`MissionGenerator::IsMissionComplete_FrameUser` `0x08130b20` reads the raw
person, crime token and optional address from Mission offsets `0x184`, `0x1c4`
and `0x204`. It scans Uplink news in list order up to the first type-2 story
whose `data1` exactly matches the person. With `HACKING`, that match completes
the job. With `FINANCIAL` or `DESTROYALL`, a mismatch between that story's
`data2` and the captured address returns the arrest retry immediately. A later
arrest for the same person cannot satisfy the claim in that scan. Without an
arrest match the reply is also a retry.

For an address match, the financial and destruction branches scan the whole
news list again. Financial needs type 1 with `data1` equal to the address.
Destruction needs type 3 with the same exact match. There are no date or
ordering comparisons between the arrest and corroboration. A matching arrest
at the expected address without corroboration calls `MissionFailed`
`0x0812f100`, subtracting twice the difficulty from the Uplink score and sending
failure mail under the raw employer name. The evaluator returns false.
`Person::Update` `0x08163a20` removes a claimed assignment only on true, so the
penalty leaves the assignment in the list.

For a successful Player claim, the hacking and financial branches increment
lives ruined. The destruction branch increments lives ruined and then systems
destroyed. All use `MissionCompleted` `0x0812f480` for the common rewards and
link hiding. The type-5 moral delta is -20 at `0x0818fbd4`.
`ConsequenceGenerator::MissionCompleted` `0x08123d90` dispatches no additional
type-5 effect. `Agent::AttemptMission` `0x08100b10` consumes an NPC queue head
without a type-5 handler.

### Frame-user offer factory

The type-5 dispatch at `0x0813ee60` calls `Generate_FrameUser(Company*)`
`0x08135ab0`, which draws a person with `GetRandomPerson` and calls the two-argument
factory `0x08134e00`. The factory truncates the extended `Normal(9,2)` result
and clamps difficulty to 9..10. Payment uses a binary32 mean of difficulty × 2200
and a binary32 deviation computed with binary64 0.3. The low clamp uses 19800
and 5940. The normal payment stores to binary32 at `0x08134e9b`. The scaled rank
increment R(3) at `0x08134ea1` precedes the subtype draw. Payment truncates toward
zero and rounds to a hundred by signed division and multiplication. Acceptance caps at 10.

The scaled subtype draw R(3) at `0x0813508b` selects `HACKING`, `FINANCIAL`,
then `DESTROYALL`.
Financial and destruction draw a computer with `GetRandomComputer` mask 8 or 2
respectively. Those two multiply the rounded payment by binary64 1.2, truncating
at `0x081357f7`. The public amount was written before that adjustment. Maximum
Contact payment is the final amount times binary64 1.1, truncated at `0x081352c7`.
The factory draws scaled R(96) hours at `0x081351da` then R(60) minutes at
`0x081351f7` into a local date and destroys it without setting the mission date. `Mission::Mission` `0x08105ae0` constructs
the create date with year 1000. `CompanyUplink::CreateMission(Mission*)`
`0x08103920` stamps the current world date for that year and inserts the offer
before the first strictly older one. Equal-date offers keep their insertion
order. `Mission::GiveLink` `0x08105220` appends the person's local computer
then the specified crime location when present. It grants no access code.
Contact has money and target answers for every subtype and a security answer
for hacking and financial.

`GetRandomComputer` `0x0815a0d0` resolves each entry in the global computer-name
preorder before testing type bits, targetable and running. It excludes Government.
`GenerateComputer` `0x0815a050` dispatches an empty mask-2 pool to Internal
Services and an empty mask-8 pool to `GeneratePublicBankServer` `0x08157500`.
That bank draws its location, then the R(999999) account cursor from
`BankComputer::BankComputer` `0x081096f0`, then the administrator password
through `GenerateComplexPassword` `0x0813fe10`. The bank starts with no customer
accounts and uses trace speed 5 and action 9. Its enabled system types 1 and 4
both have level 5. Customer login difficulty is 100. The separate administration
password and cypher use difficulty 300, and the bank captures password, voice
and cypher challenges. The native routine registers the new computer with
`World::CreateComputer` and makes no change to the company's public host.

### Standalone framing claim boundary

[Body 62](../content/sessions.md#saved-frame-user-objectives) retains the
objective in assigned, offered and NPC-queued jobs. Selected
`missions.frame-user` and [world.mail v17](../content/mail.md#frame-user-completion-mail)
evaluate evidence and apply outcomes. C++ owns ordered observations and guarded
publication. The English retry and failure captions are authored. Focused
[mail vectors](../../tests/fixtures/remove-computer-mail.json) use captured
news and verify first-arrest ordering, the wrong-crime penalty, retained claims,
counter ordering, provider replacement, rollback and reopening.

The [standalone offer rule](../content/missions.md#frame-user-generation) uses
the stored computer cohort as the insertion order for the framing index.
It composes the selected person, bank and Internal Services factories.
Public-bank birth captures its administration facts and empty financial bank
along with the computer, leaving saved current-bank ownership in place.
[Offer vectors](../../tests/frame_user_generation.py) cover the three variants,
native payment and RNG stores, person, bank and Internal Services births,
custom factories, Accept, Contact and restore.

#### Linux framing with an exhausted person pool

A read-only Ghidra replay used the pinned GOG Linux x86 executable and
entered type 5 through `MissionGenerator::GenerateMission` `0x0813ee60`.
The fixture supplied the name index and person lookups, then ran the
eligibility filter in `WorldGenerator::GetRandomPerson` `0x08156ed0`.
The index contained a targetable person with status 1, the untargetable
Player, and another untargetable person. The selector made no random
selection draw and called `GeneratePerson` `0x08156cc0` once. Its supplied
newborn pointer passed directly to the two-argument offer factory at
`0x08134e00`.

Making the other person targetable used one selection draw and skipped
the constructor. In a staged Player control, the Player was the only
targetable status-zero person. The selector used one draw and passed the
Player to the factory. The replay supplied the constructor result and
stopped at offer-factory entry in each case.

`frame-user-generation-contract` compares the scheduled empty-pool birth
with an isolated default birth started at the cursor after the type and
employer draws. It checks the resulting person and world facts, offer
terms, links and final RNG, then reopens the assigned mission in a fresh
process.

#### Framing with a blank residence or a staged Player

Replay `replay-n0ja9vro` used the pinned GOG Linux x86 game. It entered type 5
through `0x0813ee60`, ran the selector at `0x08156ed0` and continued through
`Generate_FrameUser` at `0x08134e00` and `CompanyUplink::CreateMission` at
`0x08103920`. The replay supplied actor and company lookups, random samples
and list storage. For financial and destruction, it supplied the result of
the site lookup after checking the requested mask.

The selected mailbox with a blank local address produced an offer for each
subtype. `Mission::GiveLink` at `0x08105220` appended the empty residence link
first, followed by the supplied site address for financial and destruction.
Each pass consumed 29 observed draws outside the supplied site lookup,
including two date draws before publication. A normal actor with a residence
and a staged targetable Player both produced a hacking offer with one link.
The staged Player case establishes the factory behavior for that input.

Standalone keeps the registered Player ineligible. An eligible actor with an
uncaptured residence leaves no offer or grant. The bundled rule retains the
draws and target creation from that attempt and advances the recurrence.
The paired `frame-user-generation-contract` case uses the same scheduled
financial attempt with and without a known residence. It checks the new bank,
RNG, mission ID and successor, then reopens the declined outcome.

### Earned HACKING framing

The pinned Linux x86 program at revision `1792877132011:57ded7a6:3` confirms the
attribution path. `Agent::AttemptMission_TraceUser` at `0x08100200` follows the
suspicious login in the captured suspect's name. If LogBank::TraceLog returns
another person's local computer, the investigator copies that person's raw
name into the mission before invoking consequences. The status-zero guard at
`0x08123be0` and the target's action bit 8 lead to the existing warning, arrest
and news path. The HACKING claim uses that arrest independently of its address.

The [Desktop journey](../../tests/frame_user_journey.py) starts with a fixed
rank-10 world, a populated bank, a pending NPC deletion and an ordinary log at
the intended person's residence. The first recurring draw creates the HACKING
offer. The initial Reply/Send receives the insufficient-evidence reply. The
scheduled deletion creates a type-6 offer about the actual intruder and leaves a
suspicious login. Through IP Lookup, Password Breaker and the rendered Logs
editor, the Player turns the residence entry into an outgoing connection and
changes the source of the suspicious login to that residence. Both edits retain
the incident time and overwrite the corresponding recovery copies.

Once the offer is more than seven days old, NPC uptake assigns the investigation.
The scheduled attempt follows the edited trail, queues the intended person's
warning and arrest, and leaves the original intruder active. The arrest publishes
the status and named news before the queued framing claim can earn payment.
Finance, Status and mail show the reward, rating change and completion reply.
The default uses Accept, 50-unit edits and a 19,200-credit offer. The
replacement uses Contact, two-unit edits and 777 credits. Fresh processes
resume the edited, arrest-pending, queued and paid checkpoints without writing
the input saves and compare the complete recorded state through two more HACKING
offers.

### Earned DESTROYALL framing

In the same Linux x86 reference, `Agent::AttemptMission_DeleteFile` at
`0x081009e0` calls `DataBank::Format` at `0x08112ca0` for an ALL assignment.
`Computer::CheckForSecurityBreaches` at `0x0810aec0` later consumes the file-bank
flag, draws R(4) for the category and calls `NewsGenerator::AllFilesDeleted` at
`0x08141aa0`. The resulting type-3 story stores the computer address in `data1`
and leaves `data2` empty. See the [deletion producer](file-deleter.md#all-generation-and-destruction-news).

The [Desktop journey](../../tests/frame_user_journey.py) draws a DESTROYALL
offer for the Internal Services system whose files the NPC erases. The fixture
schedules the security sweep after the NPC investigation and arrest. Reply/Send
after the same-site arrest applies the twice-difficulty Uplink penalty, shows
the employer's failure mail and retains the assignment. The sweep publishes
the deletion story for that address and clears the bank flag. The next claim
pays, adds the difficulty to Uplink, subtracts 20 from Neuromancer and increments
both lives ruined and systems destroyed.

The default uses Accept, 50-unit edits and a 22,439-credit reward. The replacement
uses Contact, two-unit edits and 932 credits. Fresh processes replay the edited,
arrest-pending, wrong-crime, queued and paid saves and compare the state through
two further visible DESTROYALL offers.

### Earned FINANCIAL framing

The pinned Linux x86 reference at revision `1792877132011:57ded7a6:3` confirms
the order. `Computer::CheckForSecurityBreaches` at `0x0810aec0` promotes the NPC's
suspicious login from 1 to 2. A later sweep calls `ConsequenceGenerator::ComputerHacked`
at `0x081228b0`, then sets the flag to 3. The consequence calls
`NewsGenerator::ComputerHacked` at `0x08142770` before checking investigation
eligibility. A TYPE 8 bank story carries type 1, the bank address in `data1` and
the log's occurrence time in its text. `Agent::AttemptMission_TraceUser` at
`0x08100200` clears suspicion when following a matching login, so the test runs
both sweeps before the investigator takes the assignment. See the
[bank breach producer](access-log-tracing.md#hacked-computer-news).

The [Desktop journey](../../tests/frame_user_journey.py) earns the investigation
from an NPC transfer between two accounts at the offered bank. It checks both
balance changes and the captured suspect and recipient. The fixture starts with
the bank's three challenges satisfied and opens Logs through the live
Administration Proceed action. The Player edits the paired bank and residence
logs. The first sweep promotes the bank login without a story. The second
reports the exact bank and log timestamp. A claim with that story alone leaves
the assignment, balance and score intact. The aged investigation follows the
edited trail and publishes the framed person's arrest at the same bank. The
next claim pays and increments lives ruined.

Default Accept pays 22,199 credits with 50-unit edits. Replacement Contact pays
932 credits with two-unit edits. Fresh processes replay the edited,
corroborated, arrest-pending, queued and paid saves through two further visible
FINANCIAL offers.

## Remove-user generation and completion

Read-only analysis in `/Users/alex/Uplink.gpr`, `/Linux/uplink.bin.x86`, used the
Linux x86 hash pinned above and saved revision `1792877132011:57ded7a6:3`.

`MissionGenerator::GenerateMission(int, Company*)` `0x0813ee60` dispatches
type 10 to `Generate_RemoveUser` `0x08132780`. This is a separate family from
type 5, which draws a person and dispatches to `Generate_FrameUser`.
The ordinary type-6 generator `0x0812f060` returns null without drawing. The
investigation-specific type-6 factories use their own callers and contracts.

The type-10 generator truncates the extended `Normal(8,2)` difficulty directly
at `0x081327b6..0x081327c2` and clamps it to at least 8. For the clamped-low
branch the payment mean and deviation are binary32 15200 and 4560. Otherwise
the mean is difficulty × 1900, with a separate binary32 conversion for each
argument and a binary64 0.3 multiplier for the deviation at
`0x08132cdd..0x08132cfe`. The payment result stores to binary32 at `0x0813280e`.
The scaled `RandomNumber(3)` call at `0x08132814` precedes the person draw.
Truncate payment toward zero, then round to a hundred by signed division and
multiplication. Maximum Contact payment truncates the extended product with
binary64 1.1 at `0x08132b43..0x08132b72`. Both rating thresholds cap at 10.

`WorldGenerator::GetRandomPerson` `0x08156ed0` traverses the person-name index,
resolves each name, and filters for targetable, status-zero people. The scaled
call at `0x08157041` draws once from the filtered pool. An empty pool calls
`GeneratePerson` without making that draw. Framing uses the same selector.
`BTree<Person*>::RecursiveConvertIndexToDArray` `0x08162770` emits each key
before visiting its left child and then its right child.
The type-10 caller rejects the Player pointer without rerolling or consuming
the date draws. Otherwise it captures the target's raw name within 63 bytes
as its sole completion field. It supplies no location link or code. Contact
is `internal@<employer>.net`. The backdate uses scaled R(96) hours at `0x08132a97`
then R(60) minutes at `0x08132ab1`. Live creation consumes both draws and uses the
current date.

`IsMissionComplete_RemoveUser` `0x08130550` scans Uplink's ordered news for
type 2 with data1 equal to that raw name. Any match counts, with no date,
computer or reason check. Missing evidence sends the insufficient-damage
retry. A matching Player submission adds one to lives ruined before common
settlement, which uses moral delta -60 from `NEUROMANCERCHANGE[10]`
at `0x0818fbe8`. `Agent::AttemptMission` `0x08100b10` has no type-10 branch
and still removes the head. Player claims can use the existing
[arrest-news producer](caught-legal-events.md#arrest-news-and-rng).

The [selected mail path](../content/mail.md#remove-user-completion-mail) uses the
raw name from [body 61](../content/sessions.md#saved-remove-user-objectives).
Lua owns the predicate and reward decision. C++ retains the ordered news and
publishes the counter, rewards, reply and queue changes together. The focused
claim checks use a fixture arrest and verify a replacement predicate that can
require a different news type. They reopen pending claims in fresh processes.
The [generation rule](../content/missions.md#remove-user-generation) shares the
selected ordinary person factory, retains the saved name and uses the existing
board/Contact controllers. Authored English offers retain the native fields and
negotiation topics.

#### Remove User with an unknown residence

Replay `replay-7qp01wdt` used the pinned GOG Linux x86 game. The type-10
factory at `0x08132780` selected a staged mailbox with a blank local address
through `GetRandomPerson` at `0x08156ed0`. The replay supplied the actor
index and lookups, board storage, formatted text and raw random samples.
It observed 28 draws after entering the factory, including both backdate
draws. The factory published the mailbox's raw name and supplied no location
link. `Mission::Save` at `0x081044b0` and `Mission::Load` at `0x08104780`
round-tripped the mission record into a fresh object. The name, contact,
payment, date and empty link list survived.

The standalone fixture uses one RNG stream across two generation deadlines.
It first declines financial framing for a mailbox with an unknown residence
and reopens with the newly created bank. The next scheduled attempt draws
Remove User for the same mailbox, keeps the bank and publishes its raw name
without a link or access code. A second reopen retains the offer and the
following deadline. The independent numeric model checks the second attempt's
terms and RNG cursor against the restored input.

#### Linux Remove User Player decline

A read-only replay of `/Linux/uplink.bin.x86` at revision
`1792877132011:0c9fe5fc:15` used the pinned Linux x86 binary.
It entered the type-10 factory at `0x08132780` with one synthetic
employer and let `GetRandomPerson` at `0x08156ed0` filter a supplied
three-person index. The probe supplied the index, name lookups, array
storage, formatting and raw random samples.

The probe staged Player as targetable and at status zero. The selector
skipped the nonzero-status row and chose Player from the two eligible
rows. The comparison at `0x08132878` returned null after 26 draws
inside the factory. The two normal samples used twelve draws each,
followed by one acceptance draw and one person draw. Neither backdate
draw ran. With the targetable flag cleared, as set by
`GeneratePlayer` at `0x08155e70`, the same samples selected the other
eligible person. That control stopped at offer preparation.

The standalone default filters Player in the
[generation host](../../src/game/mission_generation.cpp) before Lua draws
an eligible person. `remove-user-generation-contract` covers ordinary
selection, empty-pool births and save/reopen.

#### Linux Remove User with no eligible characters

A read-only Ghidra replay used the pinned GOG Linux x86 executable and entered
type 10 through `MissionGenerator::GenerateMission` `0x0813ee60`. The supplied
name index contained a targetable character at status 1, the untargetable
Player and the untargetable employer contact. The two normals and the
acceptance roll consumed 25 samples before `GetRandomPerson` called
`GeneratePerson` `0x08156cc0` without a selection draw.

The compiled person factory registered one character through
`World::CreatePerson` `0x081709e0`, then called the connection reset and record
generator. The replay supplied the name, home and phone, recorded the
person-index insertion, and checked the reset and record-generator calls at
their fixture boundaries. The factory used twelve age samples and two draws
for photo and voice. The offer factory then consumed the two date draws with
bounds 96 and 60, for 41 samples in this fixture. `Mission::SetCompletion`
`0x08104e80` stored the new character's name as the sole objective and
`CompanyUplink::CreateMission` `0x08103920` inserted the offer into an empty
board backed by fixture list storage. At the same world clock of 2010-03-24
12:30, the opening offer was dated 2010-03-23 12:15 and the live offer retained
the world date. Both offered 15,200 with a Contact ceiling of 16,720.

The [standalone scheduled check](../../tests/remove_user_generation.py)
compares the birth with an isolated ordinary person created from the cursor
after the acceptance roll. It checks the new character and world records,
the offer's objective and terms, and the cursor after both date draws. A fresh
standalone process reopens the assigned offer and the saved population. The
original-game replay stops after publication in memory.

### Earned Remove User arrest and payment

`ConsequenceGenerator::MissionCompleted_TraceUser` `0x08123be0` resolves the
first mission link and the captured culprit. A culprit at status zero reaches
`CaughtHacking` `0x08122ff0`. The computer's bit 8 schedules the NPC warning at
178 minutes and the arrest at 180. `ArrestEvent::Run` `0x08167960` sets status 1
before publishing type-2 news through `NewsGenerator::Arrested` `0x08140ac0`.
The earlier warning shares the NPC base no-op. The Linux reference and saved
revision above were rechecked for this chain.

The [Desktop check](../../tests/remove_user_journey.py) starts with a generated
Remove User offer and an NPC deletion assignment in a controlled world. The
first Remove User reply earns no payment. The NPC executes the deletion and
generates a Trace User investigation. The Player recovers the altered relay
log, follows the rendered addresses, identifies the culprit and sends the
report. That report queues the warning and arrest. Dispatching the arrest
publishes the matching news, and a new Remove User reply earns payment, raises
the lives-ruined counter and applies the type-10 moral change. Finance, Status
and the employer reply display the committed outcome.

The replacement generator changes type-10 payment to 777 and the offer interval
to six hours. Default and replacement runs compare the complete saved world and
RNG through payment and two further type-10 offers. Fresh processes resume from
the assigned, arrest-pending, queued and paid checkpoints with the same results.
Later offers exclude the arrested person. The fixture fixes the initial career
rank, NPC objective and incident seed. The check uses synthetic assets and
headless SDL Desktop input.

## Remove-computer generation and completion

Read-only inspection on 2026-11-20 reused `/Users/alex/Uplink.gpr`, exact
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base `0x08048000` and imported
SHA-256 `ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Revision `1792877132011:770c9b27:4` remained saved, with no database mutations.
These control-flow findings identify the remaining implementation dependencies;
they do not establish native execution or a playable Player mission.

| Qualified function | Address | Native contract |
| --- | --- | --- |
| MissionGenerator::GenerateMission(int,Company*) | `0x0813ee60` | Kind 8 obtains a target with GetRandomComputer(4), then calls Generate_RemoveComputer. It does not substitute an ordinary type-2 target. |
| MissionGenerator::Generate_RemoveComputer | `0x08132e70` | Draw difficulty from normal(6,2), with a lower bound of 6; retain the uncapped difficulty for payment while minimum/automatic ranks cap at 10. Draw payment and RandomNumber(3), store kind 8 with the target address as its sole completion field, add that link, configure Contact, consume backdate draws and publish the offer. |
| WorldGenerator::GetRandomComputer / GenerateComputer | `0x0815a0d0` / `0x0815a050` | Filter the global computer index by the requested TYPE bits, targetable, running and company other than Government. Draw once from a nonempty filtered pool. An empty pool selects a company and creates the requested family; mask 4 dispatches to GenerateCentralMainframe. |
| LanGenerator::GenerateLAN(char*,int) | `0x0812d5c0` | Construct LanComputer and set TYPE 0x40. This family does not enter the kind-8 mask-4 target pool. Its virtual class ID 15 separately owns the console shutdown exception. |
| MissionGenerator::IsMissionComplete_RemoveComputer | `0x08130790` | Require the target location/computer, then scan Uplink news in list order. The first type-6/exact-data1 match completes fully; the first type-5/exact-data1 match sends a partial notice and halves remaining payment before common completion. No match sends the not-yet-reported retry. |
| CompanyUplink::CreateNews | `0x08103730` | Supply the world date only for an unset date, then prepend the item. Completion therefore observes the newest matching entry first in an ordinarily published list. |
| MissionGenerator::MissionCompleted / NEUROMANCERCHANGE[8] | `0x0812f480` / `0x0818fbe0` | Common payment-status settlement precedes difficulty/Uplink and moral/Neuromancer changes. The table at 0x0818fbc0 stores signed-32 +30 for kind 8. |
| Computer::Computer | `0x0810b920` | Initialize Revelation version at Computer+0xb8 to binary32 zero. |
| Computer::Save / Load | `0x0810a340` / `0x0810a570` | Write/read four bytes at +0xb8, then the separate infection Date at +0xbc. |
| Computer::DisinfectRevelation | `0x08109d90` | A positive version calls PlotGenerator::Disinfected before clearing +0xb8; zero skips the plot call. |
| PlotGenerator::Disinfected | `0x0814e8a0` | Scan the infection list forward, advancing the index even after removal. An empty list, flag +0x26e, act 1 and incomplete special mission 4 trigger completion mail, the mission bit, ARU win code and plot scene 5/3 after three hours. |
| Computer::CheckForSecurityBreaches | `0x0810aec0` | Offline with Revelation version exactly zero: generate ComputerDestroyed news using the all-files-deleted flag. The offline branch then restores running state, disinfects Revelation and clears that flag. It skips the running branch's suspicious-log/credential-reset path. |
| NewsGenerator::ComputerDestroyed | `0x081412b0` | Consume five scaled RandomNumber(3) choices at `0x0814131e`, `0x08141348`, `0x08141372`, `0x081413c0` and `0x081413f0`. Create type 6 when all files were deleted or type 5 otherwise, with the computer address as data1 and one space as data2. Prepend through CreateNews. |
| Computer::SetIsRunning | `0x08109a50` | Change only the running byte. The existing NPC shutdown attempt does not itself generate news or delete files. |
| ConsoleScreenInterface::RunCommand_SHUTDOWN | `0x08090390` | Reject a running Proxy. Console state +0x44 selects successful reboot versus failed-kernel messages. The failure path marks the computer offline unless its virtual discriminator returns 15, and queues a later disconnect command. |
| ConsoleScreenInterface::ConsoleScreenInterface | `0x080935b0` | Initialize paused +0x34 false, wait +0x38 to -1 and SYS-deleted +0x44 false for each new interface. |
| ConsoleScreenInterface::SetCurrentDir | `0x08091870` | Lowercase the input; accept pub/usr/log/rec/sys and root. Dot and dot-dot select root. Invalid names preserve the current directory and refresh its prompt. |
| ConsoleScreenInterface::RunCommand_DELETEALL | `0x08091f80` | The initial null-argument request checks Proxy; USR also checks Firewall. Queued named callbacks set SYS-deleted, format USR or replace populated visible LOG slots with fresh Unknown sentinels without replacing the originals. |
| ConsoleScreenInterface::RunCommand / Update | `0x08092f40` / `0x08093100` | Positive command delays schedule a wait and reinsert the command at the front with zero delay. Update executes at most one command and resumes only when the deadline is strictly before the UI clock. |
| ConsoleScreenInterface::Create / Remove | `0x08091aa0` / `0x0808fea0` | Own title, border, 21 rows, editable prompt and Post. Entry appends Accessed console using Connection::GetGhost; removal unregisters all controls. |
| ConsoleScreenInterface::PostClick / ReturnKeyPressed | `0x08093260` / `0x08093420` | Return submits through PostClick. Split after the first greater-than byte, enqueue echo then parsed command then a blank line, and restore the prompt immediately. Without that byte, echo the whole input and enqueue an unrecognised command. |
| ConsoleScreenInterface::RunCommand(char*) | `0x08091470` | Lowercase the whole input and search substrings in precedence help, dir, cd-space, delete, run-space, exit, shutdown, disconnect. CD and RUN take the whole line starting at byte 3 or 4, even if their matching substring appeared later. |
| ConsoleScreenInterface::RunCommand_TEXT / TEXT_DIR / WaitingCallback | `0x080911a0` / `0x080913d0` / `0x08090890` | Shift the 21 rows and reveal the last caption over 200 milliseconds while paused. TEXT_DIR resolves the current prompt when executed. WaitingCallback unpauses the current console. |
| ConsoleScreenInterface::RunCommand_DIR / HELP | `0x08092a50` / `0x080900c0` | Front insertion reverses listing traversal. Root displays sys/rec/log/usr/pub; SYS displays kernel/os/boot until the interface deletion flag is set. USR traverses sparse extent; LOG traverses visible slots. Help lists the eight supported native commands including RUN. |
| ConsoleScreenInterface::RunCommand_RUN | `0x08090990` | Initial execution requires USR, exact lowercased file name and executable type 2. It queues start text, Started and a second-phase command delayed 1000 ms. That callback calls the Revelation, Faith or RevelationTracer plot functions for their exact names. Standalone RUN dispatches selected program rules. |
| ConsoleScreenInterface::AddUser / EXIT / DISCONNECT | `0x080908b0` / `0x08090330` / `0x08090290` | Queue session-start and raw user-name text. EXIT runs the configured next screen; DISCONNECT disconnects/resets the Player connection and opens the new-location screen. |
| ConsoleCommand constructor / destructor | `0x0808fdc0` / `0x0808fd80` | Copy a nonnull command payload and delete it with the command. The interface destructor destroys the pending list. |
| ConsoleScreenInterface::MessageDraw | `0x08093440` | Clear each row and set RGB 0.6/1.0/0.6, then call text_draw; that callee overwrites the color with DefaultText. |
| DataBank::NumDataFiles / GetDataSize / GetDataFile | `0x081119d0` / `0x081119e0` / `0x081128f0` | Return populated count, sparse array extent and a nullable indexed file respectively. USR deletion loops only below populated count; DIR traverses extent. |
| text_draw(Button*,bool,bool) / wordwraptext / SetColour | `0x08054f10` / `0x08054760` / `0x0804fe00` | text_draw selects DefaultText, wraps and draws at x+10/y+10 with 15-pixel line spacing under the button clip. wordwraptext uses the alphabet-average width and splits on spaces/newlines, leaving literal tabs intact. SetColour calls glColor3f with the selected theme color. |
| Connection::GetGhost | `0x0811fa80` | Return the preceding route address when at least two route entries exist. |
| EclGetAccurateTime | `0x08177bb0` | Return gettimeofday-derived milliseconds, independent of the game clock. |
| Computer / BankComputer / LanComputer::GetOBJECTID | `0x08109ab0` / `0x08108ea0` / `0x08117c10` | The respective virtual IDs are 20, 27 and 15. The shutdown exception is LanComputer, not the security TYPE mask. |

### Remove-computer offer arithmetic and target birth

Read-only follow-up reused the pinned clean revision `1792877132011:770c9b27:4`.
Generate_RemoveComputer's disassembly resolves the decompiler's ROUND notation:

1. Normal(6,2) returns in x87. At `0x08132e90..0x08132eb2`, save the control word,
   set rounding toward zero and FISTP directly to signed-32 difficulty. There is
   no intervening binary32 store. Clamp difficulty below 6 to 6.
2. For the clamped-low branch, mean and deviation are binary32 constants 9600
   and 2880. Otherwise `0x08133486..0x081334ba` forms signed integer
   `difficulty * 1600`, converts it separately for the two arguments, multiplies
   the deviation by binary64 0.3 and stores each argument as binary32. The 0.3
   constant at `0x081b8988` has bytes `333333333333d33f`.
3. The payment normal result is stored as binary32 at `0x08132f09`, before
   the scaled RandomNumber(3) call at `0x08132f0f`. The automatic rank is
   difficulty plus that draw, capped at 10. The minimum rank separately caps
   difficulty at 10.
4. Reload the binary32 payment and truncate it to signed-32 at
   `0x08132fcf..0x08133001`. Signed division by 100 truncates toward zero, then
   multiplication by 100 supplies the displayed and stored payment.
5. At `0x081332db..0x0813331a`, convert that rounded payment to x87, multiply by
   binary64 1.1 and truncate directly for the second SetPayment argument. There
   is no binary32 product store. The constant at `0x081b29c8` has bytes
   `9a9999999999f13f`. The first SetPayment argument remains the rounded payment.

After the payment/rank draws, the generator always calls scaled RandomNumber(96)
at `0x081331be` for hours and scaled RandomNumber(60) at `0x081331db` for minutes.
SetCreateDate uses the backdated timestamp when Game::IsRunning is false.
Recurring generation still consumes both draws.

GetRandomComputer(4) scans the native global computer-name index, retaining
matching TYPE bits, targetable/running flags and non-Government ownership. It
does not filter out the employer's own company. A nonempty pool consumes one
selection draw. An empty pool calls GetRandomCompany `0x08154c80`, preserving
its rejection draws, then GenerateComputer(company,4), which creates a central
mainframe before the mission's difficulty/payment draws. The company selector
rejects Player, Government, Uplink, Sample Company, plot companies and type zero.
The full world index must be nonempty even when its filtered pool is empty.
The standalone adapter retains canonical cohort order and appends new computers.
It resolves repeated names as described in the [fallback contract](#same-name-mainframe-fallback).
The [checked birth/offer contract](../content/missions.md#remove-computer-generation)
composes the factory, offer, authority, RNG and successor. Full startup/index
construction remains outside that supported world subset.

LAN construction is separate. WorldGenerator::GenerateLAN `0x08155110` calls
LanGenerator::GenerateLAN `0x0812d5c0`, which sets TYPE 0x40 after constructing
LanComputer. Therefore ordinary generated LANs are excluded from mask 4. Their
[class-specific Console shutdown](#shutdown-from-a-retained-lan-console)
preserves the physical computer.

### External LAN router entry

Read-only recovery used `/Users/alex/Uplink.gpr`, `/Linux/uplink.bin.x86`,
SHA-256 `ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`,
saved revision `1792877132011:57ded7a6:3`.

`LanGenerator::GenerateLAN` `0x0812d5c0` creates a `LanComputer` with virtual
class 15, TYPE `0x40`, speed 5, action 9, level 5 Proxy and Monitor, and an
unlisted world location. `LanGenerator::GenerateLANCluster` `0x0812d2f0` selects
one of five templates and links the kind-1 router to its input. Templates 0 and 1
add a main server after building the template core. `LanGenerator::GenerateRouter`
`0x08126f00` attaches a company-titled message to the router without assigning
an onward screen or access grant. In the authored loader `0x0812da90`, each
router row calls that constructor. `LanCluster::AddLanSystem` `0x081264d0`
draws discovery parameters and initializes each of those nodes at visibility 2.

`Connection::Connect` `0x08120520` starts `LanMonitor::BeginAttack` `0x0811a070`.
The monitor handles exact TYPE `0x40`. On an ordinary dial, it selects the first
kind-1 router in sparse node index order as both current and selected, then
raises its visibility to 2. A class-9 alternate location supplies an explicit
node. The startup fixture reopens a LAN with two routers whose printed labels
differ from their slots. It checks entry at the first slot, traversal to the
second router and Reset back to the first. `RemoteInterface::RunNewLocation` `0x080aed20` resets authority to Guest
at level 10, resolves the selected node's screen for class 15 and applies
ordinary offline and private-route checks. Main-server generation
`0x08127f30` sets a separate password challenge of difficulty 500, a voice
check and a parent menu with Files at level 3 and Logs and Console at level 1.

The standalone [router page](../content/authentication.md#external-lan-router)
uses an explicit saved layout for the ordinary external entry and displays
original English status copy. It publishes through the checked connection
and paired-log path. The synthetic `lan-router-entry-contract` covers a Links
dial, disconnected and rejected routes, and denial of file and Console access.
It reopens tagged and untagged saves in a second process. Record checks cover
the save body and TYPE gates.

#### Staged LAN paths

The same Linux x86 reference and saved revision establish the connected view:

| Native function | Address | Behavior |
| --- | --- | --- |
| `HUDInterface::AddUpgrade` / `LANClick` | `0x0806a5d0` / `0x0806c0d0` | An installed HUD upgrade owns the toolbar registration. The LAN callback toggles local screen 17. |
| `LanInterface::Create` / `SelectSystem` | `0x08078930` / `0x08077fe0` | The view starts at the active node. Visibility 0 has no selection effect, 1 previews an unidentified node and 2 allows selection. A selected node already in the staged path does not extend it again. |
| `LanMonitor::IsAccessable` / `ExtendConnection` | `0x08119ad0` / `0x08119ec0` | Require visibility at least 2 and test node locks and valid subnets. Path extension requires a visibility-3 link from the current path tail in either direction. Link visibility 1 and 2 identify opposite ends. `LanProbe::Tick` `0x080c9910` can reveal the far end and promote its node to visibility 1. |
| `LanInterface::ConnectClick` / `LanMonitor::SetCurrentSystem` | `0x08076590` / `0x0811a030` | Require selection to differ from the active node and exist in the path. Reset remote authority to Guest level 10, truncate after the chosen node and open its mapped screen, closing the local view when a screen exists. |
| `LanInterface::BackClick` / `LanMonitor::RetractConnection` / `LanInterface::CancelClick` | `0x08075ff0` / `0x081193b0` / `0x08076400` | Back keeps at least the entry and moves selection to the new tail. Reset starts a new attack at the router and reopens the LAN view. |
| `LanGenerator::GenerateHUB` / `LanMonitor::Update` | `0x08126de0` / `0x081194f0` | Kind-2 hubs have their own company-titled status screen. The sleeping administrator wakes on active kinds 5, 7 and 16. Router and hub movement does not trigger that wake-up. |
| `LanComputerSystem::Save` / `LanComputerLink::Save` | `0x08118410` / `0x08117dc0` | Native saves include each node’s visibility and coordinates and each link’s visibility and endpoint indices. |

`LanMonitor::ExtendConnection` checks each occupied wire slot in order,
continuing past a partially discovered match and appending the target once
when either direction of a visibility-3 wire matches. `IsAccessable` looks
for a discovered target endpoint before checking locks and subnet identity.
Discovery states remain per wire. Rechecked in Linux x86 Ghidra revision
`1792877132011:0c9fe5fc:3`.

A windowed macOS 1.6.9 probe used a copy of the seed-7 opening save.
It staged two wire slots between the router and an unrestricted hub,
with reversed endpoint order. Native extension at `0x1000e8ce0`
held at the router for the visibility pairs `(1, 1)` and `(2, 2)`.
It appended the hub once for `(1, 3)` and `(3, 1)`. Retraction at
`0x1000e9350` returned the path to the router in both successful cases.
The probe staged the endpoint fields in memory and called the monitor
directly. `lan-router-entry-contract` checks denied and successful
parallel-link traversal through LAN View and a standalone save and reopen.

The standalone adapter stores the captured unprotected router/hub graph in body 65
and stages navigation in the connection-bound `PublicServicePage`. Committing
the dial records the entry node's visibility at level 2. [LAN Scan](#lan-scan-discovery)
can publish node visibility in captures with scan parameters. LAN View is presented
inside the connected router page and uses original catalog text. Internal hops
keep the same external connection and publish no duplicate dial evidence. The
synthetic LAN journey exercises visibility, partial links, Back, Connect, Reset,
disconnect and fresh-process reopening. In revision
`1792877132011:57ded7a6:8`, `SelectSystem` gets the preview kind from the
clicked node even at visibility 1. Only the visibility-2 branch sets the
monitor's selected ID or attempts path extension. The standalone preview
uses the existing catalog kind label within the map panel. The router and
probe journeys check that inspecting a level-1 node preserves both its Unknown
map label and the route selection.

In revision `1792877132011:57ded7a6:8`, `GenerateRouter` `0x08126f00`
and `GenerateHUB` `0x08126de0` install `MessageScreen` instances.
`MessageScreenInterface::Create` `0x080a5400`
registers their body captions for a 2,000 ms reveal. Standalone starts the
reveal at dial or hub entry, with any authored note in the same caption.
The router check also covers entry without the LAN View upgrade.

In the same revision, `ConnectClick` at `0x08076590` tests staged path
membership. The lock and subnet checks belong to the new-extension path at
`0x08119ec0`. Enabling a lock through an authentication server leaves a
staged step usable until it is removed. The lock journey closes a staged
lock, enters it with Guest authority, removes it with Back and confirms it
blocks a new extension. The closed flag survives reopening.

Linux Reset at `0x08076400` runs `LanMonitor::BeginAttack`, opens the
entry node's saved page, then closes and reopens local screen 17. The
macOS button registration at `0x100032b60` binds Reset to `0x100031b90`,
which calls `0x1000e8840` to reset the attack, `0x10006c720` to open the
entry page and `0x100033480` to reopen screen 17. Ghidra revisions
`1792877132011:57ded7a6:28` and `1792887617858:2b0e7620:81`.
`PublicServicePage` keeps LAN View open while Desktop retires a parked
remote page. The main-server check resets from a live password challenge
and verifies that the entry hop and LAN View are visible and the previous
field and its Password Breaker target are retired.

##### Back at the LAN entry

Linux `LanInterface::BackDraw` at `0x080761c0` draws Back and Reset only
when the staged path has more than one node. `RetractConnection`
at `0x081193b0` returns before changing the selection if there is no hop
to remove. The macOS draw and retraction routines at `0x100031cb0`
and `0x1000e9350` have the same gates. Ghidra revisions
`1792877132011:57ded7a6:28` and `1792887617858:2b0e7620:81`.

A windowed macOS 1.6.9 probe retracted a stock LAN path to its router
while leaving a guarded terminal active. The debugger selected the
terminal and invoked Back at `0x100031df0`, then Connect at
`0x1000314b0`. The staged path still contained only the router and the
active terminal and its page stayed in place. The standalone pursuit
check verifies the Back and Reset controls before and after retraction
to the entry, then exercises the suppressed Back action.

##### LAN node preview reveal

In `/Linux/uplink.bin.x86` revision `1792877132011:0c9fe5fc:3`,
`LanInterface::SelectSystem` at `0x08077fe0` accepts any node with
nonzero visibility for inspection. It queues the kind's name without
a delay and passes its description to `EclRegisterCaptionChange` at
`0x08178710` with a duration of 2,000 ms. Staging a hop remains subject
to discovery and access checks. `BackClick` at `0x08075ff0` only
calls `LanMonitor::RetractConnection` at `0x081193b0`, which retracts
a hop and updates the navigation selection.

Standalone shows original English descriptions in the existing map preview.
`PublicServicePage` reveals text on its presentation clock. Changing the
inspected node replaces the reveal. Back and pan keep the inspected node;
closing or resetting the view retires the old caption. The router journey
checks an interrupted reveal, inspection of a still-unknown hub, the
unchanged staged path, and caption retirement on close and reopen.

##### Restaging on LAN View open

Linux `LanInterface::Create` at `0x08078930` calls `SelectSystem`
at `0x08077fe0` for the active node. When the node is known and absent
from the staged path, selection calls `ExtendConnection` at
`0x08119ec0`. That checks the target's locks and subnet and a fully
discovered link from the path tail. The macOS Create, selection and
extension routines at `0x100032b60`, `0x100030ac0` and `0x1000e8ce0`
follow the same sequence. Ghidra revisions
`1792877132011:57ded7a6:28` and `1792887617858:2b0e7620:81`.

A windowed macOS 1.6.9 run used a stock restricted terminal and staged
its link discovery. The debugger used native Spoof and Connect to enter
it. Back removed the hop and left the terminal active. Reopening LAN View
with a matching subnet restored the hop. Repeating Back and changing the
spoof to a mismatched node before reopening left the hop retracted. The
remote page stayed the same in both cases. The window measured 923 × 717.

Standalone `PublicServicePage` uses the same checked selection on open
and on a node click. The pursuit fixture follows the restored path. The
lock and subnet fixtures cover reopening with a retracted guarded hop.

#### LAN Scan discovery

Read-only disassembly and decompilation of the same Linux x86 reference used
saved revision `1792877132011:57ded7a6:3`.
`LanScan::GoClick` `0x080cb800` captures the current location and sets phase 1,
work 0 and required work 300. `LanScan::Tick` `0x080cb3f0` requires a visible
interface, checks virtual class 15 and adds the dispatched CPU units up to the
target. Once progress is positive, a location change removes the task. The
completion transition leaves the bar full and publishes the finished caption on
the next work tick. `LanScan::CloseClick` `0x080cb7c0` removes the task.

At Linux revision `1792877132011:0c9fe5fc:3`, phase 1 resolves the saved
location to its computer and checks the virtual discriminator at vtable
offset `0x1c`. A result other than 15 skips CPU work, the progress bar
update, graph reads and discovery sound. That tick still sets phase 2.
The next tick registers `Finished...` and clears the task counters. The
native lookup asserts if the location or computer is absent. The
standalone task keeps its unavailable result for unknown endpoints and
LANs missing required facts.

Both `LanCluster::AddLanSystem` `0x081264d0` and `LanComputer::AddLanSystem`
`0x08118ae0` store `RandomNumber(1024)` at node offset `0x14` and the caller's
difficulty at `0x18`. They set kind-1 routers to visibility 2. Tick visits nodes
in sparse-index order. It compares thresholds with the extended-precision work
ratio times 1024 and skips visibility 2. The x87 conversion at `0x080cb60d`
truncates toward zero. The conversion at `0x080cb6a8` similarly truncates the
installed binary32 version minus 1 minus the node's difficulty. Results 0 and 1
raise visibility to 1 and 2. The increase is monotonic and each eligible
node calls the discovery sound. The scan does not change link visibility.

<a id="scaled-lan-discovery-thresholds"></a>
Linux x86 revision `1792877132011:0c9fe5fc:4` confirms that the cluster
and computer node constructors at `0x081264d0` and `0x08118ae0`, and the
wire constructors at `0x08126020` and `0x08118a30`, all call the bounded
scaler at `0x08143e80` with 1024. `LanCluster::Merge(LanComputer*)` at
`0x08125c80` carries node thresholds into the computer and calls the wire
constructor for each saved wire. `LoadLAN` at `0x0812da90` creates the
parsed wires in a cluster and then calls that merge. The bundled `world.lan`
and `world.authored-lan` rules scale their portable draws at these same
points. New worlds preserve the draw order and use the final merge draw
for wire discovery. Reopening uses the stored thresholds.

[Selected LAN Scan](../content/tasks.md#lan-scan) exposes captured scan facts and
publishes validated visibility at CPU dispatch. It binds work to the
captured location and reports unavailable when needed facts are unknown. The
progress window combines simultaneous discoveries into one sound command per
dispatch. Body 66 retains known parameters and the updated topology. The focused
journey covers default and replacement stages, UI visibility, error rollback and
partial scan continuation through a fresh process. It also starts a scan at
the gateway, checks zero work through both ticks, then reuses the task on a LAN.
[LAN Probe](#lan-probe-discovery) owns targeted link discovery. Generated world
population remains open.

##### Scan work across a modem redial

Linux `LanScan::Tick` at `0x080cb3f0` and its macOS counterpart at
`0x1000834c0` compare the Player's literal remote address with the
captured scan address when the work counter is positive. A mismatch
retires the task before it reads the graph. The completion tick resets
the native task counters to zero and leaves its finished caption visible.
Ghidra revisions `1792877132011:0c9fe5fc:3` and
`1792887617858:aebc3458:3`.

A windowed macOS 1.6.9 probe used two saved locations that resolve to
one stock LAN computer. The debugger staged the scan and advanced it
through its first discovery. Switching the stored endpoint from the
router to its modem retired the task on the next tick and left the
other staged node hidden. A separate scan completed at the modem.
Changing the endpoint back to the router retained its finished strip
and discoveries. The debugger invoked the native CPU callbacks.

##### Disconnect before the first scan tick

`LanScan::GoClick` (`0x080cb800`) copies the dialed address to the task.
Before the world-location comparison, `LanScan::Tick` checks whether the
work counter is positive. At zero it resolves the copied address and can
publish the first discoveries after disconnect. The next tick tests the
address once work is positive. Rechecked at Linux Ghidra revision
`1792877132011:0c9fe5fc:3`. The macOS tick checks the same counter before
comparing the addresses in revision `1792887617858:aebc3458:3`.

Windowed macOS 1.6.9 replay `route-_a1gez3d` used a generated LAN from
a private seed-7 profile. The probe staged the version 3.0 scan task and the
work thresholds of two hidden nodes on that saved graph. The hub at slot 0
had threshold 68 and the terminal at slot 1 had threshold 69. The original Go
callback (`0x100083340`) captured the in-game connection endpoint with
zero work and a target of 300. The probe disconnected through
`0x1000f3430` before invoking the first CPU callback.

The first 20 units advanced work against the captured LAN and raised the
hub's visibility from 0 to 2. The terminal stayed hidden. The next 20-unit
dispatch saw the changed endpoint and removed the task before applying
work. A fresh process opened the same LAN with the hub visible, the terminal
hidden and the scan task absent. The source addresses refer to
`/macOS/Uplink`, Ghidra revision `1792887617858:aebc3458:3`.

`lan-scan-task-contract` disconnects between Go and the first CPU tick.
The first tick discovers the early node on the captured LAN. The next
retires the scan before later discoveries. Reopening retains the visibility
change and clears the transient task. `lan-generated-entry-contract`
checks retirement after work starts on a different dialed address and
verifies that a finished task can start a new scan after redial.

#### LAN Probe discovery

Read-only recovery used the same Linux x86 program and saved revision
`1792877132011:57ded7a6:3`.

| Native function | Address | Behavior |
| --- | --- | --- |
| `LanProbe::CreateInterface` / `BorderClick` | `0x080c9500` / `0x080ca4a0` | The strip picks up the active probe. `LanInterface::LanSystemClick` `0x08078fe0` offers visible nodes to `TaskManager::SetProgramTarget` `0x080dbce0`, which dispatches to the selected task and clears the selection. |
| `LanProbe::SetTarget` / `MoveTo` | `0x080ca360` / `0x080ca070` | Idle or finished probes accept a valid sparse node on virtual class 15. Reset work to 0 of 70 and move the controls below the node over 300 ms. |
| `LanProbe::Tick` | `0x080c9910` | A visible targeted task first enters the system stage. The stage consumes CPU work up to 70, identifies the node at visibility 2 and starts the 100-unit link stage. A known node finishes identification on its first stage tick. Links occupy the second half of the strip. Lost connection removes working tasks. |
| `LanMonitor::IsAccessable` | `0x08119ad0` | The link stage checks node visibility, the current node or a discovered incident endpoint, then locks and subnet conditions. `Tick` advances the bar before calling this check and reads link thresholds only if it succeeds. |
| `LanComputer::AddLanLink` / `LanCluster::AddLanLink` | `0x08118a30` / `0x08126020` | Link offset `0x08` receives `RandomNumber(1024)`. Offset `0x0c` receives the difficulty argument. Endpoints are ordered. |

Tick compares each unresolved incident link threshold with work scaled to 1024
using truncation toward zero at `0x080c9ca7`. A version below difficulty proposes visibility 1
from the first endpoint or 2 from the second. A sufficient version proposes 3
and raises the far node to at least 1. `LanComputerLink::IncreaseVisibility`
`0x08117c60` takes the maximum of old and proposed visibility. Observations of
opposite ends at insufficient version therefore keep the higher one-sided value.
Full link visibility allows path extension after the far node is identified.

Linux `LanProbe::Tick` at `0x080c9910` and macOS `0x1000824b0` update
the strip from system work before switching to the link stage. The first
link work tick adds the second half's offset. A windowed macOS 1.6.9
probe used a known, subnet-restricted terminal in a stock LAN. The debugger
staged one partially discovered link and supplied 10 CPU units per tick.
The strip measured 8 pixels at the transition, then 66 at the first link
tick. The subnet check kept the link partial. After a native Spoof of an
allowed node, the same Probe reached 72 pixels and fully revealed the link.
Ghidra revisions `1792877132011:57ded7a6:28` and
`1792887617858:2b0e7620:81`. The standalone Probe check verifies the
8-to-66 transition with the same CPU budget.

After completion, the next visible tick clears the target and work and
returns the probe to idle. A target submitted in the completed phase moves
the strip but is discarded at that reset. See the [shared targeting lifecycle](#lan-force).

The selected [LAN Probe rule](../content/tasks.md#lan-probe) stages discoveries
on the targeted LAN and uses the current connection epoch to validate each
dispatch. The graph retains those observations in body 67 and consumes them
for navigation. A stale or failed dispatch publishes
neither link nor node changes. The shared progress window places the strip below
the selected node and combines discoveries into one sound command per dispatch.
The fixture covers default and replacement rules, both partial endpoint values,
unknown far-node display, resumed probing, and newly reachable hub traversal.
The [main-server guard check](../content/authentication.md#main-server-guard-locks)
also covers captures with an unresolved link whose parameters are absent. A
guarded server can finish the probe with that link hidden. The same applies
when only a far endpoint has been discovered and the Player is elsewhere.
The focused probe fixture checks that this finishes with the link unchanged,
that an accessible node still reports missing parameters, and that a
replacement rule cannot reveal a link from an inaccessible target.

##### Probing opposite ends of one wire

Linux x86 `LanProbe::Tick` (`0x080c9910`) proposes 1 at the first
endpoint and 2 at the second when the installed version is below the
wire's difficulty. `LanComputerLink::IncreaseVisibility` (`0x08117c60`)
keeps the higher value. `LanMonitor::IsAccessable` (`0x08119ad0`) uses
the endpoint recorded by that value for a target elsewhere in the LAN.
Ghidra revision `1792877132011:0c9fe5fc:3`.

A windowed macOS 1.6.9 probe isolated one existing router-to-hub wire
with threshold 512 and difficulty 4. It made each end current in turn
and called the native Probe tick (`0x1000824b0`) with version 3. Both
checks held at 49 work units and published at 50. The wire went from
hidden to 1, then to 2. From a third node, the first endpoint failed
the access test and the second passed. The staged hop still refused
extension. A version 4 Probe on the second endpoint raised the wire
to 3 at 50 and the hop succeeded. The debugger staged the discovery
state, active node and CPU work.

`lan-probe-task-contract` uses an alternate wire to reach the second
endpoint with Probe 3. It checks the one-sided result, the unavailable
direct hop in LAN View and the retained observation after reopening.

##### Disconnect before probe work

Linux `LanProbe::Tick` at `0x080c9910` and macOS `0x1000824b0` check
`Person::IsConnected` before consuming any CPU work in either stage. In a
windowed macOS 1.6.9 run, the debugger staged a visible but unidentified node
for the system stage, then used an identified router with an eligible hidden
link for the link stage. In each case it set the remote address to the local
address at zero work and dispatched 100 CPU units. The probe left the task
registry, its strip disappeared, and node and link visibility stayed unchanged.
This check exercised the CPU dispatch after disconnect. Ghidra revisions
`1792877132011:0c9fe5fc:3` and `1792887617858:aebc3458:3`.

The standalone `lan-probe-task-contract` disconnects through the desktop in
each zero-work stage, checks task and strip removal and compares the full LAN
graph before reconnecting and launching a fresh probe.

Disconnecting before the startup tick differs from either work stage.
In Linux revision `1792877132011:0c9fe5fc:3`, `LanProbe::Tick`
(`0x080c9910`), `LanForce::Tick` (`0x080c8250`) and
`LanSpoof::Tick` (`0x080cc980`) all enter phase 1 from a stored target
and publish their caption before reading the connection. The next
work tick retires the task if disconnected, with no discovery or other
target change. The Probe journey disconnects before that startup tick and
verifies both dispatches and the unchanged LAN.

##### Redial between LAN tool dispatches

Linux `LanProbe::SetTarget` (`0x080ca360`), `LanForce::SetTarget`
(`0x080c8820`) and `LanSpoof::SetTarget` (`0x080ccfc0`) retain the
physical LAN pointer at offset `0x28`. Their work ticks validate the
node on that computer and check `Person::IsConnected` without comparing
dialled addresses. `Connection::Disconnect` (`0x0811fff0`) calls
`LanMonitor::EndAttack` (`0x08119470`) to clear the monitor. It leaves task
retirement to the work tick. `LanMonitor::BeginAttack` (`0x0811a070`) resolves
the new dialled location to its computer and chooses its router or modem.
These Linux reads used revision `1792877132011:0c9fe5fc:3`. The distinction
from Scan follows from static control flow.

Standalone Probe keeps the target when the next dispatch sees the same
physical LAN. `lan-generated-entry-contract` holds the
CPU clock while disconnecting from the router and dialling its modem.
Scan retires on the first resumed tick. The task list shifts and Probe
proceeds to link discovery on the next tick.

##### Probe across a dial to another destination

Linux `LanProbe::Tick` at `0x080c9910` and macOS at `0x1000824b0`
read the target system and incident wires on the captured computer.
In the link stage they update the progress strip before checking access
through `0x08119ad0` or `0x1000e9020`. That predicate resolves the target
slot on the currently monitored LAN and rejects it when the monitor is
inactive. Ghidra revisions `1792877132011:0c9fe5fc:4` and
`1792887617858:aebc3458:3`.

Two windowed macOS 1.6.9 runs staged visibility and one threshold on
generated LANs in a private profile. Probe reached 69 system units before
disconnect and redial. One more unit identified the captured system and
started link work. On the second LAN, the matching slot was visible but
unidentified at 50 link units. The original wire and its far node stayed
hidden. Identifying the matching slot on the second LAN admitted access.
At 51 units, the original wire became fully discovered and its far node
became visible. The second LAN's wire held its staged visibility.
With a public-server redial, the captured system still became identified.
The link stage reached 100 and kept the original wire and far node hidden.

The bundled `tasks.lan-probe` selects live admission through the v2
host and continues discovery on the captured topology. `lan-subnet-contract`
holds the CPU clock across each dial and verifies both outcomes through
the Desktop. Its v2 replacement delays link publication to its chosen
work limit. A v1 replacement retains the same-LAN scope.

##### Probe across a subnet reset

Linux `LanInterface::CancelClick` (`0x08076400`) calls
`LanMonitor::BeginAttack` (`0x0811a070`). That routine rebuilds the
internal route and resets the spoof to −1. It keeps the same remote
connection. `LanProbe::Tick` (`0x080c9910`) advances link work before
calling `IsAccessable` (`0x08119ad0`), which reads the current spoof.
Ghidra revision `1792877132011:0c9fe5fc:3`.

A windowed macOS 1.6.9 run loaded a private copy of the seed-7 opening
save. The debugger selected a stock subnet-restricted terminal, supplied
a matching spoof and staged one partial wire at threshold 512 with its
neighbor hidden. The native Probe at `0x1000824b0` reached 20 link-work
units. Calling the Reset callback's attack routine at `0x1000e8840`
cleared the spoof while preserving the remote address and the task.
At work 50 and 100, the wire stayed partial and the neighbor stayed hidden.
The cutoff at 50 would have revealed the wire with the spoof still active.
Ghidra revision `1792887617858:aebc3458:3`.

`lan-subnet-contract` exercises the same work boundaries through the
standalone Reset control. It verifies preservation of the connection and
the active Probe, then uses a fresh spoof and a new Probe to discover the
wire and neighbor.

##### Probing from a subnet-restricted radio receiver

Linux `RadioTransmitterScreenInterface::Connect` (`0x080aa870`) uses
`ForceExtendConnection` (`0x08119e20`) to enter a matched receiver. The
forced hop bypasses the subnet test for that step. `LanProbe::Tick`
(`0x080c9910`) still calls `IsAccessable` (`0x08119ad0`) during link work.
That predicate skips the discovered-endpoint requirement for the current
node and checks its subnet separately. Ghidra revision
`1792877132011:0c9fe5fc:3`.

A windowed macOS 1.6.9 run loaded a private seed-7 opening save. The
debugger assigned a stock receiver a subnet list from the same LAN and
staged its single wire and neighbor as hidden, with threshold 512 and
difficulty 3. Native radio Connect (`0x100068fa0`) entered and identified
the receiver. With no spoof, the native Probe (`0x1000824b0`) reached
100 units without revealing either. With a matching spoof staged and
the receiver still active, a fresh Probe kept both hidden at 49 units
and showed the full wire and the neighbor at visibility 1 at 50.
Ghidra revision `1792887617858:aebc3458:3`.

The synthetic `lan-radio-contract` enters by radio with no discovered
incident wires, runs Probe to completion, then uses the in-game Spoof
tool and re-probes from the same receiver. It checks publication at
50 units and preserves the staged route across both attempts.

#### LAN main server

In the pinned Linux x86 reference above, `LanGenerator::GenerateMainServer`
`0x08127f30` attaches a company-titled Local Area Network welcome and OK to a
kind-5 node. `MessageScreenInterface::Create` `0x080a5400` registers a
2,000 ms caption reveal. OK (`0x080a59e0`) and Return (`0x080a5890`)
open the configured next page at any point during or after the reveal.
The welcome leads to Authentication Server / Authorisation required.
Its ordered rows are UserID / password verification and Voice Print Analysis.
The first opens PasswordScreen (difficulty 500), with easy, regular or complex
password generation chosen by the captured security argument. The second opens
the voice screen (type `0x1b`). Both return to the same parent.
[PasswordScreen Update and NextPage](password-administration.md#live-bank-administration)
`0x080a98e0` and `0x080a9780` compare the caption, set Admin/1 on success,
write the accepted-password log and run that next page.
`HighSecurityScreenInterface::ProceedClick` `0x0809bf40` takes the maximum child
level starting at 1. Below 10 it grants Valid, runs the menu, resets the child
levels to 10 and increments the high-security hack count. The menu routes File
Server (3), Log Server (1, target 0) and Console (1) back to Main Menu.

`LanInterface::ConnectClick` `0x08076590` accepts a different node on the
staged path. `LanMonitor::SetCurrentSystem` `0x0811a030` resets authority to
Guest/10. The route and its physical log bank stay in place.
`ConsoleScreenInterface::RunCommand_SHUTDOWN` `0x08090390` first rejects a
running Proxy. After deleted system files, the kernel failure still ends the
connection, but the virtual class-15 branch skips `Computer::SetIsRunning(false)`.
The [LAN administrator pursuit](#lan-administrator-pursuit) covers the follow-up
starting with the active main-server node.

The [captured main-server contract](../content/authentication.md#captured-lan-main-server)
uses a persisted kind and the shared password/voice, menu and console rules.
The shared caption controller reveals the original English welcome. Entry
requires known challenge facts.
The [selected LAN factory](../content/world.md#selected-lan-creation) supplies
these facts for generated layouts. `lan-main-server-contract` covers
staged entry, the welcome reveal, Return during the reveal, default and
replacement voice playback, child retirement, the permission split,
missing-kernel disconnect and a fresh-process reopen.

##### Shutdown from a retained LAN Console

A read-only replay of the pinned Linux x86 game staged the path
`[3, 7, 15]` with the Console open. The compiled LAN Connect handlers
extended it through page-less node 18 and set Guest at level 10.
The compiled SYS deletion callback at `0x08091f80` set the retained
Console's local flag. `RunCommand_SHUTDOWN` at `0x08090390` used the
computer associated with the retained Console page and left it running.
A control with the ordinary computer's class routine stopped it
immediately and queued the same commands.

The queued waits, in order, were 500, 500, 2,000, 4,000, 5,000, 2,000
and 3,000 ms. The first six commands produced the startup and failure
captions. The last ran `RunCommand_DISCONNECT` at `0x08090290` and
requested disconnect, connection reset and the new-location screen.
`ConsoleScreenInterface::Update` at `0x08093100` kept each command
queued at equality and dispatched it one millisecond later. The harness
supplied the clock and recorded caption and screen calls.

`lan-main-server-contract` exercises SYS deletion and shutdown on
the retained page after the same hop. It checks that the physical route
and Console remain at the final deadline, then checks the disconnect,
retired controls and surviving computer through a standalone reopen.

#### Main-server guard locks

On the pinned Linux x86 revision `1792877132011:57ded7a6:3`,
`LanGenerator::GenerateLAN_Level2Cluster` `0x0812cad0` choices 2 and 3
assign three lock node IDs to the main server at offsets 0x24, 0x28 and 0x2c.
`LanMonitor::IsAccessable` `0x08119ad0` checks those slots for kind 5. It
skips empty indices and refuses access if any referenced lock's primary
field at offset 0x24 is 1. The server itself carries the references.
`LanMonitor::ExtendConnection` `0x08119ec0` and the link stage of
`LanProbe::Tick` `0x080c9910` use that predicate.
`LanInterface::SelectSystem` `0x08077fe0` builds the guard markers from
the clicked main server's slots after the nonzero visibility check. This
also runs when visibility is 1 and the staged selection stays on another node.
`LanBackgroundDraw` `0x08076ee0` checks that each marker refers to an
existing slot and does not consult the lock's visibility.
`LanGenerator::LoadLAN` `0x0812da90`
dispatches each MAINSERVER row to `GenerateMainServer` `0x08127f30`.
Each call creates its own Welcome and high-security screen chain and returns
a new node index for the row's guard assignments. The menu uses the physical
computer's FileBank, LogBank and Console. `LanCluster::Merge` `0x08125c80`
remaps each node's guard references.

The [standalone contract](../content/authentication.md#main-server-guard-locks)
stores the three slots in body 76 and exposes them through the selected LAN
factory. The route validator and the checked Probe host share the lock
predicate. LAN View outlines guards at any discovery level. The existing authentication
server or bridge controls each guard's lock state.

`lan-main-server-guard-contract` exercises an authored topology. It checks the
partial unlock, Probe, outlines for a discovered and a hidden guard, ordered
save fields and the main server's own entry gate. The session-record check rejects
malformed slots and references outside the LAN or to a different kind of node.
The startup check imports a
synthetic LAN with two main servers, reopens its save and verifies independent
locks, passwords and challenge progress. It rejects a stale child result and
checks Files, Logs and Console permissions after password and voice acceptance.

##### Guard changes during Probe work

Linux `LanProbe::Tick` at `0x080c9910` advances the link-stage counter and
calls `LanMonitor::IsAccessable` at `0x08119ad0` on each tick. In a windowed
macOS 1.6.9 run, the debugger staged an identified main server with a
partially discovered wire at threshold 512 and a hidden neighbor. It enabled
the third guard after 20 link work units. The next dispatch reached 50 units
but kept the wire partial. Clearing the flag let the same Probe fully reveal
the wire and expose its neighbor at 70 units. Work finished at 100. The run
used the native Probe tick at `0x1000824b0` and checked the access predicate
at `0x1000e9020` on both sides of the guard change. Ghidra revisions
`1792877132011:0c9fe5fc:3` and `1792887617858:aebc3458:3`.

The standalone `lan-main-server-guard-contract` targets the server through
LAN View, stages the same guard flag changes and verifies the same work,
wire and node observations on its synthetic topology.

##### Force and Probe in one CPU cycle

Linux x86 `SvbCycle` (`0x0817b060`) dispatches tasks in registry order.
`LanForce::Tick` (`0x080c8250`) clears the lock flag before returning.
`LanProbe::Tick` (`0x080c9910`) reads the guard during its own link tick.
Ghidra revision `1792877132011:0c9fe5fc:3`.

A windowed macOS 1.6.9 probe used native `SvbCycle` (`0x1000b44a0`)
with Force and Probe each receiving five units. The debugger staged Force
at 95 units, Probe at 90 units and one closed guard on the stock main
server. At the next cycle, Force finished and Probe reached 95, the first
work value that met the wire threshold with those allocations. When Force
ran first, Probe fully revealed the wire and identified its far node at
level 1 in that cycle. When Probe ran first, both visibility values held
until its next tick at 100 work units. The debugger staged the task list
order and progress. Ghidra macOS revision `1792887617858:aebc3458:3`.

`lan-main-server-guard-contract` launches and targets both tools through
the standalone desktop in each order. It checks the opening of the final
guard and the different discovery ticks on a synthetic LAN.

#### LAN administrator pursuit

`Player::Update` `0x08165760` calls `LanMonitor::Update` `0x081194f0` for a
connected player, after the security monitor. A dormant administrator wakes
when the current node is kind 5, 7 or 16. `LanMonitor::SysAdminAwaken`
`0x08119480` calls `NumberGenerator::RandomNormalNumber(10, 5)` and
`EclGetAccurateTime` `0x08177bb0`. At `0x081194af..0x081194e5` the normal
result is stored as binary32, truncated toward zero, multiplied by 1000 and
added to elapsed milliseconds. The update waits for that deadline, enters at
the first index of the staged path and calls `Connection::BeginTrace`
`0x0811fe60`. This leaves a running trace in place and requires positive trace
action to start a new one. The next deadline and each hop repeat that delay
draw. `LanMonitor::GetNodeIndex` `0x081192a0` scans the current staged list.
If there is no next node, the administrator returns to the alert phase using
another delay. Matching the player's node is tested before the timer and
arms the catch for the following update.

On catch, `WorldGenerator::GetRandomAgent` `0x08156aa0` chooses from the name
tree's eligible cohort, with agent creation when empty. Next
`MissionGenerator::Generate_TraceHacker` `0x081343b0` creates the type-6
investigation with the LAN as its first link and PLAYER as its subject.
`LanMonitor::Update` places the mission at the front of the investigator's
queue and removes that entry from the board. At `0x08119737..0x08119756` it
truncates the extended normal `(30, 10)` draw to a game-second offset and
schedules the named attempt. It clears pursuit, disconnects and resets the
player connection. This path skips ordinary advance and assignment effects.

The Linux x86 disassembly at revision `1792877132011:0c9fe5fc:3` confirms
the timer's binary32 store at `0x081194af` before truncation at
`0x081194ca`. The catch path truncates directly at `0x0811974f`.
With portable seed 1294143, an independent rational calculation with
binary32 running-sum stores gives approximately 10.999999969 for the
timer and 31.999999938 for the catch offset. Their native conversions
produce 11,000 milliseconds and 31 game seconds. The pursuit check pins
both values, the shared state after twelve draws, and the timer boundary
at one millisecond before and exactly at equality.

Read-only reinspection at revision `1792877132011:57ded7a6:8` confirms the
three phases of `Player::Update` `0x08165760`. `SecurityMonitor::Update`
`0x0811ec50` can call `Connection::BeginTrace` before `LanMonitor::Update`.
`World::Update` `0x081702f0` visits the Person tree only after `Date::After`
admits the tick. `Player::Update` supplies the gameplay call to
`LanMonitor::Update`; the wall timer alone cannot advance pursuit. The final
connected-state check guards the physical trace and caught-hack
dispatch. The [standalone pursuit](../content/authentication.md#lan-administrator-pursuit)
uses this order on connected LAN ticks with the selected v11 security rule.
It supports captured main servers (kind 5) and [log servers](#lan-log-servers)
(kind 16). The [kind-7 File Server entry path](#lan-file-server-slot)
remains unresolved. Linux `LanMonitor::Update` at `0x081194f0` and macOS
`0x1000e9a10` check the existing pursuit state and the `hud_lanview`
highlight before running the phase switch. An awake state without the
highlight plays the siren and highlights the button when present. A
sensitive-node wake therefore arms the timer before the sound and highlight.
LAN Force calls the same wake routine outside the monitor. Ghidra revisions
`1792877132011:57ded7a6:28` and `1792887617858:2b0e7620:81`.
A windowed macOS probe dialled a stock LAN and registered a temporary HUD
button under the native ID. The debugger called the wake and monitor routines.
The wake changed the phase and armed the timer. The first monitor call added
the highlight, and the next retained it at the same timer value. The standalone
Force and sensitive-node checks verify that the siren command follows that
highlight timing.
`LanBackgroundDraw` `0x08076ee0` draws status text for states 1, 2 and 3
and leaves the line empty in state 0. LAN View uses original captions for
the corresponding alert, following and caught phases. Its journey checks
the caption on initial opening, pursuit restart and reopening after arrival.

In Linux x86 revision `1792877132011:0c9fe5fc:3`, the wire pass in
`LanBackgroundDraw` calls `LanMonitor::GetNodeIndex` at `0x081192a0`
for both endpoints and the administrator. That lookup returns the first
staged occurrence. A fully discovered wire receives the path overlay only
when the first endpoint positions are adjacent. The overlay marks the
wire as followed when the administrator's index reaches the later
endpoint. An administrator outside the staged path has index −1.

The standalone keeps its own wire geometry and colors. The pursuit
fixture checks the administrator marker, the followed wire and the
remaining staged wire in one frame. The radio fixture revisits a receiver
and verifies that a wire adjacent only to the second visit keeps its
ordinary color. Path selection can still use the latest visit.
The [investigation contract](../content/missions.md#lan-catch-investigation)
uses the same type-6 factory and NPC scheduler as the other mission paths.
`lan-pursuit-contract` checks the native numeric conversions on a synthetic
session RNG vector, staged path changes, a selected delay replacement, a failed
catch and the named attempt after fresh-process restore. It also checks that
overdue monitor work can mark paired disconnect logs on a LAN catch tick, the
LAN catch can precede a due physical trace hop, and a v10 replacement receives
the combined update event. A draw check holds the game date at the world-update
gate before alert and at an elapsed wall-clock deadline, then admits the next
tick. The RNG remains the standalone session RNG.

#### LAN log servers

Read-only recovery on the pinned Linux x86 program at revision
`1792877132011:57ded7a6:3` follows `LoadLAN` at `0x0812da90` into
`GenerateLogServer` at `0x081279e0`. The constructor adds kind 16 and chains
a company-titled welcome to a difficulty-300 PasswordScreen. The welcome
uses the shared `MessageScreen`, with the same reveal and input as the main
server. Security argument 1 selects the easy password pool, 2 the regular
pool and other values the complex generator. The accepted password opens a
LogScreen with target 0 on
the physical LAN computer. The constructor leaves the log screen's next page
at -1, so Close at `0x080a4420` does not navigate. Entry into the node wakes
the [administrator](#lan-administrator-pursuit) before password acceptance.

Selected LAN factories may author a log server and its node-local password.
The standalone reveals its original English welcome and accepts OK or Return
before completion. It uses the checked PasswordScreen and the physical
computer's paired logs. The accepted-password evidence, scoped log grant and
page publish together. `lan-log-server-contract` checks
authored routing, Return during the reveal, Password Breaker binding, pursuit,
log access, selected permission denial, failed page preparation and
fresh-process restore. The default layout factory's routes retain their
existing nodes.

#### Scaled constructor file and log draws

In the pinned GOG Linux x86 program, `WorldGenerator::GenerateInternalServicesMachine`
`0x08159230`, `WorldGenerator::GenerateCentralMainframe` `0x081587f0`,
`LanGenerator::GenerateLAN` `0x0812d5c0` and `LanGenerator::LoadLAN`
`0x0812da90` draw file type with bound 2 before drawing its normal size.
They then draw the encryption and compression flags, each with bound 2.
`NameGenerator::GenerateDataName` `0x0813fae0` draws the suffix with
bound 99,999. A set compression flag draws its level with bound 5.
A set encryption flag draws its level with the same bound after
compression. All of these precede file insertion.

Each constructor draws its log count with bound 10. For every log,
`WorldGenerator::GetRandomLocation` `0x08154e50` draws a slot in the
complete address index. All these bounded calls use
`NumberGenerator::RandomNumber` `0x08143e80`. The default
`org.hackerelite.base` company-world factories scale one portable
31-bit draw per call. The constructor vectors cover file data, paired
logs, the later administrator password and final RNG state. The
read-only Ghidra queries used revision `1792877132011:0c9fe5fc:4`.
The queried instruction ranges match the pinned executable byte for byte.

#### Constructor log source order

Read-only checks of the pinned Linux x86 program at revision
`1792877132011:57ded7a6:3` confirm that `GenerateInternalServicesMachine`
`0x08159230`, `GenerateCentralMainframe` `0x081587f0`, `GenerateLAN` `0x0812d5c0`
and `LoadLAN` `0x0812da90` call `WorldGenerator::GetRandomLocation` `0x08154e50`
for each background log. The new computer's location is already in the tree
when each constructor starts the log loop.

`World::CreateVLocation(VLocation*)` `0x08170aa0` inserts entries by address.
`BTree<VLocation*>::PutData` `0x080f9a70` compares raw keys with `strcmp` and
places lower or equal keys on the left. `ConvertIndexToDArray` `0x08162a60`
uses `RecursiveConvertIndexToDArray` `0x081629e0` to emit the current key,
then visit the left and right branches. `GetRandomLocation` draws one slot
from that complete key array and resolves it through `World::GetVLocation`.
The default standalone factories draw against the same traversal over
their candidate address cohort.
[Generated log source contract](../content/world.md#generated-computer-log-sources)

#### Mounted LAN definitions

In the pinned Linux x86 program at revision `1792877132011:57ded7a6:3`,
`WorldGenerator::GenerateAll` `0x08162650` runs `LoadDynamics` `0x081556e0`
after random world creation. `LanGenerator::LoadLAN` `0x0812da90` reads the
mounted `.txt` member through the DOS-to-Unix stream. The header supplies
the computer name, company, address and integer map position. A matching
existing location skips the file. A new location passes `VerifyVLocation`
before the company or LAN is created. Its child checks at `0x0816fd90` and
`0x0816f640` limit the address to 23 bytes and the map position to
X 0–593, Y 0–314. The authored position consumes no placement draw.
The lookup at `0x0812ddc1` uses the address. `World::CreateComputer` at
`0x08170b00` inserts the computer into the name tree and associates it with
that address. The equal-name branch at `0x08172ac4` inserts a new tree node.
`GenerateCompany` `0x0815a770` creates the ordinary facilities, mailbox and
stock history first. The loader then selects the boss and administrator and
creates the separate, untargetable type-0x40 computer at the declared address.
It uses trace speed 5, trace action 9, a level-5 proxy and a level-5 monitor.

The startup fixture imports a second LAN with the existing computer's name
and a distinct address and company. Both remain separate through reopen.

The loader draws company size, growth and alignment with normal parameters
`(20, 20)`, `(10, 20)` and `(0, 50)`. The `FISTP` conversions at
`0x0812de91`, `0x0812ded3` and `0x0812df1c` use the truncating control word
and consume the extended results directly. Ordinary company generation has
separate binary32 stores for size and growth. The authored provider truncates
directly. The startup fixture imports a second definition from a copy of the
first saved world. Its size draw is just below 25 and would round to 25 through
binary32. The fixture checks that the new company gets 24.

The file then supplies four sections delimited by period lines. Node rows
hold a printed label, a factory tag, integer diagram coordinates and four
signed integers for security and three assignments. The factory's returned
slot receives the assignments at `+0x24`, `+0x28` and `+0x2c`. The printed
label is consumed without acting as the slot. A modem can also supply a
phone-number remainder. The Linux loader `0x0812da90` treats a remainder
shorter than three bytes as missing and passes a null pointer to the modem
constructor. The Windows loader `0x004567b0` checks the same minimum. The
macOS loader `0x1000f95b0` takes its fatal-error path at that cutoff.
The modem constructor `0x08127150` first draws a valid map position. It copies a
supplied number beginning with `0` or draws ten digits otherwise. The default
provider follows the Linux fallback. The startup fixture checks that `0` and
`01` produce the same aliases, discovery facts and final RNG as omitted fields,
and dials `012` after reopening without its source. The constructor inserts
the unlisted location into the world's address tree through
`World::CreateVLocation(VLocation*)` `0x08170aa0` before building the modem
screens and adding the cluster node. When the next modem calls
`GenerateValidMapPos` `0x08155fd0`, the previous alias is in the position
check's location array. The credential constructors use the easy pool for
security 1, a word for 2 and a complex password for other values.
`LanCluster::AddLanSystem` `0x081264d0` then draws the node's discovery threshold
and sets the router's visibility to 2. Link rows carry two slots and a binary32 X/Y anchor for
each endpoint. `VerifyLanLink` checks the values before `AddLanLink`
`0x08126020` stores them and draws the link's discovery threshold. Subnet
rows add the allowed slot to the named node before `LanCluster::Merge`
`0x08125c80`. The loader ignores a missing owner slot. Merge remaps each
stored allowed slot, assuming that it exists in the cluster.
`LanMonitor::IsAccessable` `0x08119ad0` requires a matching spoof ID when
the allowed list is nonempty. `LanComputer::AddLanLink` `0x08118a30` draws
the threshold again
during merge, which also remaps the existing alias to its merged modem node. The
slot-based `HideData` `0x08126830` passes the note to `0x08126660`. It appends a
blank line and the note when the node's secondary screen index at `+0x20`
resolves to a MessageScreen. Router (`0x08126f00`), hub (`0x08126de0`) and
lock (`0x08126c30`) use their status page in both screen slots. The modem
uses its password screen first and its dial-up message second (`0x08127150`).
The terminal uses its accepted message (`0x08127c90`), and the fax printer
uses its only message (`0x081268c0`). The session key server has no secondary
screen (`0x08126b00`).

The authored radio constructors at `0x08127020` and `0x081269e0` create the
transmitter and receiver nodes and their screens. The receiver uses its message
as the secondary screen. `LoadLAN` writes the first two declared assignments
to receiver offsets `+0x24` and `+0x28`, the same fields that hold whole GHz and
tenths in `GenerateLAN_Level4Cluster` `0x0812b320`. `Merge` remaps these
offsets only for authentication, isolation bridges and main servers. The
authored path consumes no frequency draw. The transmitter's `Connect`
`0x080aa870` reads both fields directly and selects the first exact match in
node order. The tuning controls permit whole GHz 140–180 and tenths 0–9.
`LoadLAN` and `Merge` retain receiver nodes with other pairs, so those receivers
can still have wired links and a status note. The transmitter cannot tune to
those pairs.

The [C++ decoder](../../src/resources/lan_definition.cpp) preserves declared
row order, printed labels, raw assignments, both link anchors, subnets, and
authored phone and note bytes. It recognizes all 13 factory tags in dispatch
order. It requires named header and section fields. Malformed rows fail with
the resource key and line number. The [mounted reader](resource-mounts.md#directory-discovery)
supplies keys in load order and applies loose overrides. The
[fixture](../../tests/fixtures/lan-definition.txt) exercises all node tags,
and the [resource probe](../../tests/resources_probe.py) checks DOS line
endings, legacy note bytes, fractional anchors and malformed input. The GOG
Linux sample decodes to 16 nodes, 17 links, two subnets and two terminal notes.

The [standalone startup](../content/world.md#mounted-lan-definitions) reserves
the location after ordinary official assignment and calls the selected authored
LAN provider. The default reuses the selected company, security, file and log
rules and applies declared slot relationships to the saved graph. The first
save retains the modem alias, declared radio frequency and notes on the seven
node kinds with a secondary message. The startup fixture uses original content
to exercise the initial save, router and modem entry without the source file,
and explicit provider selection. The fixture also enters an untunable receiver
over a wired link and checks that `(159, 10)` does not match `160.0` on the
transmitter. The save keeps the node and note with the frequency absent. The
desktop journeys cover router, hub, lock and receiver status, plus direct and
password-gated modem entry. The startup check also places multiple authored
modems on a constrained map and verifies that later aliases avoid the earlier
positions. It checks that a subnet row with a valid node and a missing allowed
slot causes the standalone to skip the member before creating its company or
consuming RNG. The [seeded Linux opening](session-start-date.md#seeded-linux-authored-lan-and-opening-events)
separately compares the stock Sample LAN and scheduled events in the
complete opening.
The standalone displays the router, hub, lock, receiver and modem status
bodies immediately, including any note.

#### Authored LAN link anchors

`LanCluster::VerifyLanLink` `0x081257b0` checks the two system slots, four
fractions in the inclusive range 0 to 1, and nonnegative security. It accepts
repeated endpoint pairs and links with both ends on one node. Each valid row
reaches `LanCluster::AddLanLink` `0x08126020` for one discovery draw. Merge
`0x08125c80` visits the rows in slot order and calls
`LanComputer::AddLanLink` `0x08118a30` for a second draw per row. After merge,
`LanInterface::LanBackgroundDraw` `0x08076ee0` multiplies the four binary32
fractions at link offsets `+0x18` through `+0x24` by the corresponding node
type's width and height. It adds the node origin and the view's offsets. Link
visibility 1 shows the source marker, 2 shows the destination marker, and 3
draws both markers and the connecting line. The branch loads both node
positions and bases visibility on the wire field. The separate
`SelectSystem` path at `0x08077fe0` requires a visible node for preview
and level 2 for selection. Rechecked in Linux x86 Ghidra revision
`1792877132011:0c9fe5fc:3`.

The standalone applies those fractions to its own LAN button rectangles.
[Save body 85](../content/sessions.md#saves-and-compatibility) retains the
four fractions. The router-entry journey checks the rendered line and both
one-sided marker cases before and after a fresh-process restore. It also
checks a saved wire to a hidden node and a one-sided marker on that node.
The node remains hidden and a staged path to it is rejected. For a link
without anchors, the journey checks the fallback marker at the known node's
bottom-edge midpoint. The marker sits on the node's border and its position
depends only on that node. The startup fixture checks ordered parallel and
loopback links with distinct anchors and difficulty. From the same seed,
adding one parallel row leaves node generation
unchanged and shifts the sequence of saved link thresholds by one draw. The
three overlapping thresholds verify that the extra cluster draw comes before
the merge draws. The Probe journey discovers both parallel links and reveals the
shared neighbor in one tick, then checks the saved link observations in a fresh
process. [Import contract](../content/world.md#mounted-lan-definitions)

#### LAN fax printers and session key servers

In the pinned Linux x86 program at revision `1792877132011:57ded7a6:3`,
`WorldGenerator::LoadDynamics` at `0x081556e0` enumerates `data/lans/*.txt`.
`LoadLAN` at `0x0812da90` dispatches `FAXPRINTER` to `0x081268c0` and
`SESSIONKEYSERVER` to `0x08126b00`. They add kinds 15 and 12. They create
company-titled status messages whose next page stays at the MessageScreen
constructor's -1. `MessageScreenInterface::Create` at `0x080a5400` reveals
the text over 2,000 ms. `ConnectClick` at `0x08076590` uses the node's entry screen
at offset `0x1c`. `HideData` at `0x08126660` appends a blank line and the
loaded text to the note screen at offset `0x20`. The fax printer sets both
offsets to the same screen. The session key server sets the note screen to -1.
The [administrator wake test](#lan-administrator-pursuit) excludes both kinds.

The standalone uses authored node kinds, original English status text and
catalog-backed fax notes. `lan-status-nodes-contract` checks staged entry,
reveal, separate notes per node, physical connection scope and a fresh process
resolving the retained note ID to revised text.

#### LAN File Server slot

`SelectSystem` `0x08077fe0` indexes the LAN View table at `0x08204a80`
with a 20-byte stride. Kind 7's name pointer at `0x08204b0c` points to the
File Server label. `LanMonitor::Update` includes 7 in the administrator wake
test. The label and wake test establish recognition of the numeric kind.
The same table supplies the labels Switch for kind 3 and Mail Server for
kind 6.

In the pinned Linux x86 program at revision `1792877132011:57ded7a6:3`, the
13 callers of typed `LanCluster::AddLanSystem` `0x081264d0` pass kinds 1, 2,
4, 5, and 8 through 16. Call-reference lookup reports no function callers for
typed `LanComputer::AddLanSystem` `0x08118ae0`. The pointer overloads
`0x08125960` and `0x08118ac0`
also accept existing nodes from cluster merges. `LoadLAN` `0x0812da90` has
no File Server tag. The mounted Humble Linux x86 and GOG datasets both
resolve one `data/lans/*.txt` member, `data/lans/sample.txt` in `patch.dat`.
Its SHA-256 is `59581d39bfa4a13903c5624b327856ce47b6f0f11b0aac042c7dd6e7105e57fc`
in both datasets. It defines no File Server. This check includes all nine
mounted archives and loose LAN text files in those two roots.

The separate Humble Linux x86 executable has SHA-256
`4a10297e6b6dca45d07c1f884137969f7a98be1bad03b950ce99a7bf0c362198`.
Its disassembly has 13 direct calls to typed cluster insertion at
`0x081264f0`. Each passes a literal kind in the first argument after
`this`. Together they pass 1, 2, 4, 5 and 8 through 16. Typed computer
insertion at `0x08118b00` has zero direct calls or jumps. `LoadLAN` at
`0x0812dab0` dispatches to the same 13 named generators.

The GOG Linux x86-64 program `/Linux/uplink.bin.x86_64` has on-disk
SHA-256 `528ad882edf20519c6b8243512eca0c5aab81a5528ac2506558899fcd157b3db`
and saved revision `1792874149574:69fb315e:3`. Its Ghidra references and ELF
disassembly identify 13 direct calls to the typed cluster overload
`0x004c4f60`. Each supplies a constant kind in ESI. The values are 1, 2, 4,
5 and 8 through 16. The typed computer overload `0x004b85c0` has no direct
call references. The loader at `0x004caf20` calls the named generators for
authored node types, with no File Server path in that dispatch.

The macOS retail 1.6.9 application has no decoded `data/lans/*.txt`
member. The six-archive macOS mount also returns an empty result for the
bundled Mac demo. A direct read of the demo's eight archives finds the
same `sample.txt` in `patch.dat`, outside that mount. The bundled Linux
demo's seven archives have the same single member and hash.
Ghidra's `/macOS/Uplink` program and the retail Mach-O both have SHA-256
`05d9fbee1da9aa4690354ceee20fc9c1d1df7a5103dab9568be6a7931994386c`.
In saved revision `1792887617858:2b0e7620:3`, the loader at `0x1000f95b0`
dispatches the same 13 tags and has no File Server branch. The node
constructor at `0x1000e74a0` has 15 direct calls. The 13 authored and
generated factories write kinds 1, 2, 4, 5 and 8 through 16 at node offset
`+0x08`. The remaining calls come from the serialized-object factory at
`0x10000af10` and the typed insertion function at `0x100103ad0`. Ghidra's
sole reference to typed insertion, at `0x10035fe14`, is that function's
delta in the Mach-O `LC_FUNCTION_STARTS` table. Cluster merge at
`0x1001034c0` moves existing node pointers. The virtual loader at
`0x1000e7a40` reads the saved kind and both screen IDs.

The GOG Windows x86 reference `/Windows/uplink.exe` at revision
`1792874248630:d5580f73:3` has imported and on-disk SHA-256
`806bf0015e88bb61ecd390f9f51b8590adae08024852cb6e17d5a87328a3d1da`.
The authored loader at `0x004567b0` calls 13 node generators. All 13
direct calls to cluster insertion at `0x00453d60` supply kinds 1, 2, 4, 5
and 8 through 16. The modem disassembly at `0x00455431` supplies kind 11.
The generator at `0x004546b0` refers to File Server screen text and inserts
kind 5, a main server. The Windows resource mount resolves the same
`data/lans/sample.txt` hash as Linux. Its 16 nodes consist of routers,
hubs, locks, authentication servers, main servers, modems and terminals.

Read-only ELF disassembly of the bundled Linux x86 1.31 demo extends the
search to an earlier build. Its SHA-256 is
`74b6f135b90d0ae23e7a3b6ec9ff3808955aff9c396c127a4665e107cfc0c08d`.
The typed cluster insertion at `0x08108d20` has 13 direct calls with
kinds 1, 2, 4, 5 and 8 through 16. The typed computer overload at
`0x080f40b0` has no direct call or jump reference. The LAN builder
references the File Server menu text and reaches typed insertion at
`0x08107aae` with kind 5. The generic object factory at `0x08055975`
allocates a node without supplying its kind. These checks cover
constructor call sites and archived LAN definitions.

The Linux constructor at `0x08118240` initializes the kind to zero. Its
three direct callers are the two typed insertion overloads and the generic
`CreateUplinkObject` factory at `0x080572b0`. The pointer overloads insert
the supplied object with its existing kind. `LanComputerSystem::Load`
`0x081185a0` reads the kind at `+0x04` and the entry and note screen IDs at
`+0x1c` and `+0x20`. This was rechecked at revision
`1792877132011:57ded7a6:28`.
`ConnectClick` `0x08076590` uses the stored entry screen. A kind-7 capture
would need the owning computer's pages to establish its entry, permissions
and page transitions.

##### Node writes after creation

The additional Linux constructor entry at `0x081182c0` also initializes
the kind to zero. The address references to the two typed insertion
functions outside their call sites are in `.eh_frame_hdr`, `.eh_frame`
and `.gcc_except_table`. The `LanComputerSystem` vtable at `0x081b06e8`
contains the existing load and save methods, object identity, printing
and destructor entries. The macOS vtable at `0x100347638` exposes the same
operations. Its additional constructor entries at `0x1000e7310` and
`0x1000e77f0` are referenced by `LC_FUNCTION_STARTS`.

In Linux, Scan `0x080cb3f0` and Probe `0x080c9910` call
`IncreaseVisibility` `0x08117c20`, which writes node offset `+0x10`.
Force `0x080c8250` clears the lock state at `+0x24` and wakes the
administrator. Spoof `0x080cc980` records the selected subnet in the LAN
monitor. The connection path reads the existing kind, and the macOS
cluster merge `0x1001034c0` uses it to decide which controller references
to remap. The inspected actions use the kind already on the node.

A disassembly scan of the pinned Linux x86 and macOS x86-64 executables
looked for a direct 32-bit immediate store of 7 at their respective kind
offsets (`+0x04` and `+0x08`). The 24 Linux matches are outgoing stack
arguments at `[esp + 4]`. The macOS scan returned zero matches. This scan
covers immediate stores. The Ghidra review covers the constructors,
serialization, merge and LAN tool paths above at Linux revision
`1792877132011:57ded7a6:28` and macOS revision `1792887617858:2b0e7620:3`.

##### Stock creation and profile loading

The remaining node constructor path in each inspected GOG retail binary
belongs to saved-object loading. Linux x86
`CreateUplinkObject` (`0x080572b0`) is called only by the list, array and
tree readers (`0x08057aa0`, `0x08058d70`, `0x08059460`) and the warning
event reader (`0x0816f390`). Each caller reads an object ID from the save
and calls the object's virtual Load after allocation. The LAN reader at
`0x081189a0` loads the node array through that route. The macOS equivalents
are the factory `0x10000af10`, the four readers `0x10000ce20`,
`0x10000e6d0`, `0x10000ad70` and `0x1001491b0`, and the LAN reader
`0x1000e76e0`. Both node loaders read the kind and page IDs from the stream.

The Linux x86-64 constructor at `0x004b7e80` has three direct callers in
the disassembly. The typed cluster insertion has the 13 calls described
above. The typed computer insertion has none. The third constructor
caller is the object factory at `0x0040ff10`, called only from the four
save readers. The LAN reader at `0x004b8430` uses the array reader
`0x00411740`, and the node Load at `0x004b8120` reads kind and page IDs.
The Windows constructor at `0x004529d0` has two direct callers, typed
cluster insertion and the save object factory (`0x004ba1b0`). The two
instruction references to its vtable belong to construction and
destruction. That factory has four call sites in the equivalent save
readers. The LAN reader at `0x00451ff0` loads the array via `0x004bb050`.
The vtable's Load at `0x004520f0` restores kind, entry and note page IDs.
These reads used Linux x86 and macOS revisions
`1792877132011:57ded7a6:28` and `1792887617858:2b0e7620:81`, Linux
x86-64 revision `1792874149574:69fb315e:4` and Windows revision
`1792874248630:d5580f73:3`.

The Humble macOS i386 executable has SHA-256
`c03c62505e60e7f3cafb09e87f4b10ceb34e0284e6abfed29afd812a1b2b098e`.
Read-only Mach-O disassembly locates the authored loader at `0x00174640`.
Its 13 node tag branches reach the same 13 factories that pass literal
kinds 1, 2, 4, 5 and 8 through 16 to typed cluster insertion
`0x0016f110`. The File Server menu on the main server branch still
belongs to kind 5. The typed computer insertion overload
`0x001526a0` has no direct call or jump references.

The i386 node constructor at `0x00152560` has three direct call sites.
Two are the typed insertions. The third is the saved-object factory at
`0x00017320`. That factory's four call sites read an object ID and invoke
virtual Load on the new object. The node vtable at `0x003b98c8` points to
Load at `0x001517c0`, which reads the kind at offset `+0x04` and both
page IDs at `+0x1c` and `+0x20`. A scan for direct immediate stores
of 7 at `+0x04` found only 25 stack argument writes. The six decoded
archives and loose Resources tree for this distribution contain no
authored LAN definition or bundled profile.

The first Nakatomi release (1.2, 10 July 2002) also recognizes kind 7.
The Linux and Windows LAN name tables have 20-byte entries and point
kind 7 to File Server at `0x0821a20c` and `0x005611fc`, respectively.
The `mods.txt` in both patches lists `LANSYSTEM_FILESERVER`. Each
`patch.dat` has one LAN, `data/lans/sample.txt`, with SHA-256
`9caff8507919177a49f91accf80db583affc4d5a1ad3e0d663bbbc764f8d1b8a`.
Its 16 nodes use Router, Hub, Terminal, Authentication, Lock, Modem
and Log Server. Neither patch supplies a saved profile.
[Archived publisher downloads](https://web.archive.org/web/20020802015059/http://www.introversion.co.uk:80/uplink/otherfiles.html)

Both builds create kinds 1, 2, 4, 5 and 8 through 16 in the 13
factories. In Linux each passes a constant kind to typed cluster
insertion at `0x080e48e0`. Typed computer insertion at `0x080d2860`
has no direct callers or jumps. In Windows each factory calls the
constructor and writes its kind on the returned node. The authored
tag cases at `0x0044dfc4` through `0x0044e2de` reach those factories.
The main-server factory adds the File Server option and writes kind 5 at
`0x0045466d`.

| 1.2 build | Node constructor | Saved-object factory | Node loader |
| --- | --- | --- | --- |
| Linux x86 | `0x080d2ad0` | `0x08053690` | `0x080d2be0` |
| Windows x86 | `0x00412810` | `0x004d3d70` | `0x00412920` |

In each executable the remaining constructor call is from the
saved-object factory. Four save readers call that factory and dispatch
to virtual Load. The node loaders read the kind at `+0x04` and the
entry and note pages at `+0x1c` and `+0x20`. These are static reads
of separate copies unpacked with UPX 5.3.0. The unpacked Linux SHA-256 is
`208d8c93b903148df1b8f037ec94860508e5289edda2cb71d316e8fef03198e6`.
The unpacked Windows SHA-256 is
`76a837829dd79ceb1a442a92408178dec6c02e0982ba06b32f00024cc93ba0bd`.
[Archived Linux patch](https://web.archive.org/web/20051227190011id_/http://www.introversion.co.uk/uplink/downloads/linuxpatch1.2.tar.gz) ·
[Archived Windows patch](https://web.archive.org/web/20030707102605id_/http://www.introversion.co.uk/uplink/downloads/patch1.2.exe)

The archived Linux retail patches 1.54 and 1.55 list `LANSYSTEM_FILESERVER`
in `mods.txt`. The authored loader in each stripped ELF reaches the same 13
factories as the Ghidra reference. The constructor calls supply literal kinds
1, 2, 4, 5 and 8 through 16. The factory that adds File Server to the menu
passes kind 5. The typed computer insertion has no direct call or jump in
either executable. The constructor's remaining caller allocates objects for
four save readers, which invoke the virtual loader. The node loader reads
the kind at `+0x04` and the page IDs at `+0x1c` and `+0x20`.
[Publisher release announcement](https://forums.introversion.co.uk/viewtopic.php?t=37053) ·
[Patch archive](https://files.holarse-linuxgaming.de/native/Spiele/Uplink/Patch/)

| Patch | Authored loader | Typed cluster insertion | Typed computer insertion | Node constructor | Save object factory | Node loader |
| --- | --- | --- | --- | --- | --- | --- |
| 1.54 | `0x08136d64` | `0x0812e30c` | `0x081210fe` | `0x08120d2c` | `0x080575c2` | `0x081204c6` |
| 1.55 | `0x08127606` | `0x0811f658` | `0x081131a6` | `0x08112dd4` | `0x08056ec6` | `0x08112382` |

The 1.54 executable SHA-256 is
`2028d19f780f32f6db6b82c7d16f6ff527c710e632dcfa419c4ff98bf18945f9`.
The 1.55 executable SHA-256 is
`e0fbe34c4cef203145677782a2a91627cd00ad9857492820d0dca8c9467b1c77`.
Each patch's four data archives contain the same `data/lans/sample.txt`
as the GOG mount and contain no saved profile. The patches were inspected
on macOS without running their executables.

The Linux 1.31 static and dynamic retail patches also supply that same
sample in `patch.dat` and contain no saved profile. Both contain packed
executables. UPX 5.3.0 produced separate files for read-only disassembly.
Each typed cluster insertion has 13 direct calls with the same literal kinds
as the later patches. Neither typed computer insertion has any direct
call or jump. In both builds the other constructor call is in the object
factory, which has four callers that read from the save and dispatch to the
virtual loader. That loader reads the same kind and page offsets.
[Patch archive](https://files.holarse-linuxgaming.de/native/Spiele/Uplink/Patch/)

| 1.31 patch | Typed cluster insertion | Typed computer insertion | Node constructor | Save object factory | Node loader |
| --- | --- | --- | --- | --- | --- |
| Static | `0x080e8fa0` | `0x080d6db0` | `0x080d7020` | `0x08057900` | `0x080d7130` |
| Dynamic | `0x080e4e10` | `0x080d2c20` | `0x080d2e90` | `0x08053770` | `0x080d2fa0` |

The unpacked static executable SHA-256 is
`221130f0c3672b5826d2c42b6246c854f9b190f90e4e9ec00a78b14661809c6a`.
The unpacked dynamic executable SHA-256 is
`70a742e933d01fc50ee5ed84c78dbd17b37d95a76b66725a37a66f67adf65767`.

The Windows 1.54 and 1.55 demo installers were unpacked on macOS without
running them. A read-only PE disassembly finds 13 calls to typed cluster
insertion in each executable. The first stack argument supplies literal
kinds 1, 2, 4, 5 and 8 through 16. The factory that adds the File Server
menu passes kind 5 at `0x0044f0ff` and `0x00453ab5`, respectively.
Each node constructor has two direct callers. Typed cluster insertion
writes the kind. The other caller is the saved-object factory, which has
four callers that dispatch to the object's virtual loader. In both demos,
the loader reads the kind at `+0x04` and the entry and note pages at
`+0x1c` and `+0x20`.

| Windows demo | Typed cluster insertion | Node constructor | Save object factory | Node loader |
| --- | --- | --- | --- | --- |
| 1.54 | `0x0044e0e0` | `0x0044c9a0` | `0x004ac3c0` | `0x0044c330` |
| 1.55 | `0x00452cf0` | `0x00451900` | `0x004ac4e0` | `0x00451070` |

The extracted 1.54 executable SHA-256 is
`af102cf4d49f5b0c4e7d52165febba38477a948b02dc06e0f91f7b2521bd9415`.
The extracted 1.55 executable SHA-256 is
`0801c5a83048f2041f180821dd395a07e3c3112ed6ce7fda5f932df18770e510`.
The two installers contain no profile. Each ships nine archives with the
same single `data/lans/sample.txt` hash as the GOG mount and no `.usr`
or `.sav` members. [Publisher's 1.55 demo announcement](https://forums.introversion.co.uk/viewtopic.php?t=37053)

The FreeBSD Ports archive preserves the Linux x86 1.55 demo, whose
executable identifies itself as `1.55DEMO`. Its SHA-256 is
`988138155b700b7930564454dbe651a930891a27d051fbd259277007a13bda1b`.
The package checksums match the extracted executable and all nine data
archives. The only LAN definition is the same `data/lans/sample.txt`
as the GOG mount. There are no bundled `.usr` or `.sav` profiles.
[FreeBSD package archive](https://archive.freebsd.org/old-releases/i386/6.4-RELEASE/packages/linux/)

Read-only ELF disassembly traces `LanGenerator::LoadLAN` at `0x08126e86`
through 13 node tags. Its typed cluster insertion at `0x0811eed8` has
13 direct callers, passing kinds 1, 2, 4, 5 and 8 through 16. The factory
at `0x0811fefa` adds the File Server menu option and passes kind 5.
The typed computer insertion at `0x08112a26` has no direct callers or
jumps. The node constructor at `0x08112654` is called by both typed
insertions and the saved-object factory at `0x08056e16`. The four
factory callers dispatch to virtual Load, which reads the kind and
the entry and note pages at `+0x04`, `+0x1c` and `+0x20` for this
node type (`0x08111c02`).

The Linux x86, macOS and Windows profile entry points
(`0x0804de90`, `0x100002020` and `0x00409870`) open the selected
Player profile from its `.usr` path. An inventory of the inspected GOG
retail data found no `.usr` or `.sav` members across the nine Linux,
nine Windows and six macOS archives. There were no loose files in their
`data/lans` roots. The Linux and Windows archives contain the same
`sample.txt` described above. The macOS archives supply no authored
LANs. The separate [world.dat payload](resource-mounts.md#separate-worlddat-payload)
is an audio file read by the startup check. The Windows file is byte-identical.

The Humble Windows 1.6 NSIS installer
(`uplink-windows-1.6-1344894496.exe`, SHA-256
`0b0ca4d19808bf4ea051a85251f71c2416251d9326b23480b3ed260d06b50686`)
contains an executable byte-identical to the GOG Windows reference
listed above. An inventory of the extracted tree and the nine decoded mount archives
found no loose LAN definitions or `.usr` or `.sav` profiles. The sole
LAN member, `data/lans/sample.txt` in `patch.dat`, has the same hash
as the GOG member. The separate `world.dat` is byte-identical to GOG
Linux's. This was a static inspection on macOS.

The Ambrosia Mac packages `Uplink_1.3.2.sit`, `Uplink_1.3.3.sit` and
`Uplink.sit` (1.3.4) match the catalogued SHA-1 values. All three share
the same eight data archives, whose sole authored LAN is
`data/lans/sample.txt`. That member matches the GOG Linux member byte
for byte. The separate `world.dat` decodes to audio. The extracted
packages contain no world profiles. In 1.3.4, the `Users/options` file
starts with `SAV56`. The options reader at `0x10080100` opens this
filename and checks that header before loading settings. The separate
`Uplink_134_update.sit` matches its catalogued hash and contains only
the replacement program, readme, registration and Finder resources.
[Archived Ambrosia releases](https://www.macintoshrepository.org/11883-uplink)

Read-only 32-bit PowerPC inspection traced the same 13 authored node tags
to kinds 1, 2, 4, 5 and 8 through 16 in each build. In 1.3.2 and 1.3.3,
the factories pass those kinds to typed cluster insertion. In 1.3.4,
the factories call the node constructor and write the same kinds
directly. In each build the `MAINSERVER` factory creates the File Server
menu option and assigns kind 5 to the node.

| Version | PEF executable SHA-256 | First authored tag reference | Main Server kind assignment |
| --- | --- | --- | --- |
| 1.3.2 | `9a23da0bf0b510edc4cdb228fd1db2803d91eddadb0e1a94848ae02da4711a8a` | `0x100bc168` | `0x100c07e0` |
| 1.3.3 | `37df0b4bdf8a526bfe87750805741d175273ad82ee19c48be1dcb95cea8b2d46` | `0x100bc0d8` | `0x100c0750` |
| 1.3.4 | `edca221f32001eddec0b84f735dda57c12b73c521f3f31a49bf8253a031d4c5e` | `0x100d2434` | `0x100cc298` |

The Ambrosia 1.6.1 `Uplink.dmg` matches catalogued SHA-1
`d0ddfd30d8bbd20ef8f17d3710dd1a65109d7cf6`. The HFS image and its six
decoded resource archives contain no authored LAN definitions or profiles.
The universal executable contains PowerPC 7400 and i386 slices. In the i386
slice (SHA-256
`2e074e907d09ff4b55a75df5d58ed9a5b4c92253084cf7905090cf0b8950adc9`),
`LanGenerator::LoadLAN` at `0x001ab6e0` recognizes the same 13 authored
tags. All 13 direct callers of typed cluster insertion at `0x0019fcb0`
pass kinds 1, 2, 4, 5 and 8 through 16. The main server factory at
`0x001a1380` adds the File Server menu option and passes kind 5 at
`0x001a1833`. This was a static inspection of the image and the i386
loader. [Archived Ambrosia disk image](https://www.macintoshrepository.org/11883-uplink)

The local Linux demo and Strategy First Windows demo both identify as
version 1.0 in the unpacked executables. Each supplies six archives with
281 file members. None are LAN definitions or profiles. The Linux package
contains only those archives, its executable and its readme. The Windows
demo installation log lists no LAN or profile files. These demos predate
explorable LANs. [Introversion's development history](https://www.introversion.co.uk/subversion/)

The Bonus Disk archive contains one profile member,
`beginning/v006/save/save1.sav`. Its `beginning/beginning.html` index
identifies that build as version 0.06, and the matching executable's
save-path string names that file. The file begins with a `GAME` header
and version `SAV5` (SHA-256
`1b04b2d8a0b5541fe7714fc506f8d12833ef2df508894dd129b6965fdf44968c`).
The GOG Linux x86 compatibility check in `Game::LoadGame`
(`0x0805b270`, revision `1792877132011:0c9fe5fc:3`) accepts version
tags from `SAV56` to `SAV62` before loading the world. The Bonus Disk
profile predates the explorable LANs introduced in the 1.2 Nakatomi
patch. [Introversion's development history](https://www.introversion.co.uk/subversion/)

For these stock inputs, generated and authored LANs use the listed
typed factories and their fixed kinds. Kind 7 has no stock generation
or authored tag in those paths. The save readers can restore a supplied
kind 7, with its supplied page IDs. The staged checks below establish
what the assigned page does. Entry and permissions for an unstaged
captured record remain conditional on its own topology and pages.

##### Unsupported authored node rows

The pinned Linux x86, macOS x86-64 and Windows x86 authored loaders warn
when the type token matches none of the node factories. The Linux branch
at `0x0812eff2` returns to the row loop at `0x0812e333`. macOS jumps from
its warning branch at `0x1000fa161` to `0x1000f9e02`. Windows warns at
`0x00457169` and jumps to `0x00456e7c`. All three branches bypass node
creation and assignment writes, then read the next row. An authored
File Server tag therefore adds no node or slot. Later link and assignment
indices still refer to the nodes actually created.

The standalone resource decoder skips the unsupported row and keeps
the ordered supported nodes. The resource probe inserts a File Server
row between two supported ones and checks the same nodes, link endpoints
and annotations. The authored startup fixture mounts a definition with
that row before its terminal and verifies the saved graph and restored
router and modem access. The [loaded-node dispatch](#macos-file-server-dispatch-on-a-staged-kind-7-node)
uses the entry and note pages supplied by the save record.

##### macOS fresh-world inventory

Six windowed retail 1.6.9 sessions at revision `1792887617858:2b0e7620:3`
started independent worlds with seeds 7, 42, 123456, 161803, 271828 and
314159. Each used an isolated profile and set only the seed for the
generator. The probe counted each computer's occupied LAN slots at New
Game return and checked the node vtable and sparse-array count. The six
worlds contained 42 LANs each and 518, 502, 505, 590, 539 and 496 nodes
respectively. All 3,150 nodes used other kinds. Recorded dispatch draws
covered all seven level-zero choices, all six level-one choices, all four
level-two choices and all four choices of the shared upper-tier constructor.

##### macOS checkpoint inventory and serialization

Windowed macOS retail 1.6.9 at revision `1792887617858:2b0e7620:3`
loaded private copies of three checkpoints from registration, the Act 5
warning and the unaligned aftermath. The computer-name tree at
`World+0x3e0` exposed 42 type-`0x40` computers and 505 occupied LAN node
slots per checkpoint. Each had the same kind counts. None contained kind 7.

The probe inserted two synthetic kind-7 nodes into an existing LAN through
`0x100103ad0`. The first supplied entry and note IDs of -1. The second
borrowed the existing main server's page IDs. Insertion allocated no pages.
Native save and load (`0x1000e7b00` and `0x1000e7a40`) preserved both
records with their supplied IDs at `+0x20` and `+0x24`. The Connect
callback (`0x1000314b0`) applies the same staged-path and entry-ID checks
to every kind. An entry ID of -1 skips screen dispatch. The fixture supplies both page assignments.

##### Resolution of saved LAN page IDs

The Linux x86 `Computer::Save` and `Computer::Load` at `0x0810a340` and
`0x0810a570` serialize the sparse screen array at `Computer+0xe0`.
`LanComputerSystem::Save` at `0x08118410` writes the node's entry ID
separately. `ConnectClick` at `0x08076590` sets the active node and
trims the path before checking the entry ID. For an assigned ID,
`RemoteInterface::RunScreen` at `0x080ae120` resolves the connected
computer and retires the old page before looking up its requested slot
through `Computer::GetComputerScreen` (`0x0810a990`). The page type
selects the controller. An empty or invalid slot takes the fatal
invalid-screen branch. Entry −1 skips the dispatcher and preserves the
previous page. Ghidra revision `1792877132011:0c9fe5fc:3`.

The macOS 1.6.9 dispatcher at `0x10006c720` follows the same order.
Its screen lookup at `0x1000d9ee0` checks the sparse slot, and the
missing-slot branch at `0x10029a9c0` prints the invalid-screen diagnostic
and traps. These failure paths were inspected statically.

A windowed retail process reopened private copies of the two opening
saves and resolved the node references against each owning computer's
screen array. It read the page type through the same virtual getter as
the dispatcher and classified Generic subtype 6 as Files.

| Opening seed | LANs | Node entry references | Node note references | Files pages in the screen arrays |
| ---: | ---: | ---: | ---: | ---: |
| 7 | 42 | 518 | 391 | 42 |
| 123456 | 42 | 505 | 380 | 42 |

All 1,794 entry and note references resolved, and none pointed to the
84 Files pages. The captured arrays establish that a Files page can be
present without a node binding. A retail kind-7 entry, its permissions
and its return page still require an unstaged source.

##### Locally saved macOS profile inventory

The macOS x86-64 1.6.9 loader reopened private copies of two existing
profiles from the local Uplink application-support directory. Immediately
after load, the probe walked each computer's LAN node array and used the
native screen lookup at `0x1000d9ee0` on every assigned entry and note ID.
It reproduced the seed-7 control's 518 entry and 391 note references.

| Profile | LANs | Node entries | Assigned notes | Unresolved references | Kind-7 nodes |
| --- | ---: | ---: | ---: | ---: | ---: |
| Local profile 1 | 42 | 502 | 376 | 0 | 0 |
| Local profile 2 | 42 | 499 | 373 | 0 | 0 |

Both source profiles remained byte-identical. The tested executable's
`__TEXT,__text` section matches the packaged 1.6.9 executable
with SHA-256 `05d9fbee1da9aa4690354ceee20fc9c1d1df7a5103dab9568be6a7931994386c`.
The two loaded graphs add 1,001 node observations. The same read-only
inventory also reopened the [GrandTour launch and queued-victory saves](#macos-grandtour-continuation-from-paid-shinyhammer).
The world computer count rose from 398 to 411. Both saves retained 42
LANs with 518 entry and 391 note references, all resolved, and no
kind-7 nodes. Neither replay staged LAN nodes or page assignments.
Both input saves remained byte-identical. A kind-7 node with a saved
entry page is still needed to check the page, permissions and Close
destination.

##### LAN entry and Files return on Windows and Linux x86-64

The pinned Windows x86 build registers Connect at `0x00450c30`
at the LAN View callback registration call `0x00451de2`. Linux x86-64 registers
`LanInterface::ConnectClick` at `0x0042b9c0`. Both require a selected
node different from the active one and present in the staged path.
They set the active node, reset the remote principal to Guest at
level 10, and trim the staged path before reading the saved entry.

Windows reads the entry at node offset `+0x1c` and Linux x86-64
reads it at `+0x20`. Neither Connect callback consults the node
kind when deciding which page to open. Entry −1 returns before both
the remote and local screen dispatchers, leaving the previous page
and LAN View open. An assigned slot is passed with the physical LAN
computer to the remote dispatcher. When that returns, the local
dispatcher removes LAN View.

| Operation | Windows x86 | Linux x86-64 |
| --- | --- | --- |
| Active node and Guest reset | `0x0045b170` | `0x004b9a80` |
| Remote screen dispatch | `0x004ad2b0` | `0x0045b340` |
| Sparse screen lookup | `0x00419070` | `0x004abe60` |
| Missing screen branch | `0x004adca2` | `0x0045b515` |
| Files Close callback | `0x004336e0` | `0x0044b6e0` |

The remote dispatcher removes the prior screen before looking up the
slot. A missing assigned slot reaches the fatal diagnostic. Files
Close reads the return ID registered with the widget and resolves
the computer by its address. Return ID −1 skips screen dispatch.
Otherwise Close dispatches the saved return slot on that computer
and leaves the active LAN node in place. These static checks establish
how an assigned page runs on both builds. The stock kind-7 slot and
its permissions still require an unstaged record.

##### macOS File Server dispatch on a staged kind-7 node

On the same windowed macOS build, a private registration checkpoint
supplied the LAN, its router and hub link, and a subtype-6 File Server
page. The probe replaced the hub's kind with 7, marked the node and link
discovered, and assigned the existing page as the entry. Native save and
reload retained the assigned node and page. The native dial callback
(`0x10003d1a0`) connected a two-location route to the LAN.

- Selecting the node without staging it left the active node and router
  page unchanged when Connect ran (`0x1000314b0`).
- After staging the node through `0x1000e8ce0`, an entry ID of -1 moved the
  active node and reset the remote principal to Guest at security level 10.
  The router page stayed open.
- With the assigned entry restored, the same callback moved to the node,
  reset the principal to Guest at level 10, and dispatched the File Server
  page through `0x10006c720`. The native interface created the title and
  first row widgets. Its computer lookup (`0x1000db810`) resolved the LAN's
  physical computer. The File Server row lookup (`0x1000580c0`) returned
  six files and one free-space row from that computer's file bank.

The initial dispatch probe stopped at a null dereference in the HUD
update when it resumed after these checks.

##### macOS File Server controls after reload

A fresh windowed process on the same macOS revision loaded a private
copy of the staged save through `0x100002020`. It ran 12 app frame updates
after each stage before the next debugger action. The native Dial and
Connect callbacks took the Player from the router to the assigned Files
page as Guest at security level 10. The first file row reached the native
draw callback at `0x1000584e0`.

Invoking the registered row callback at `0x100057da0` with its widget
appended matching file-access entries to the physical LAN's two log
banks. The Files page stayed open. The registered Close callback at
`0x100057c10` opened page 15, the return ID saved in the borrowed Files
page. The active LAN node was still 14 after the transition.
Decoding the retained macOS 1.6.9 checkpoint identifies slot 15 as a
menu (type 0x21). Five copies of that menu list Files at slot 12, Logs
at 13 and Console at 14. All 42 Files pages in the save have this
four-page sequence at their own slot numbers. The menu options require levels 3, 1 and 1
respectively, which leaves all three disabled for Guest at level 10.

The offline check used the sparse screen writer at `0x10000e560`, the
Generic writer at `0x1000dd300`, the menu writer at `0x1000debf0`, and
the option writer at `0x1000ded90`. The Close callback at
`0x100057c10` dispatches the saved return slot on the owning computer.
The save identifies the borrowed return menu. An unstaged kind-7
assignment and any other entry or return configuration remain open.

A second windowed macOS 1.6.9 probe opened the borrowed Files page, set a
test principal at level 1 and connected to a staged kind-7 node whose entry
was −1. Connect at `0x1000314b0` calls the node setter at `0x1000e8c80`
before checking the entry ID. The setter reset the principal to Guest at
level 10. The prior Files page and its widget registrations stayed in place.
The existing row reached `0x1000584e0` again during the next 12 app frames.
Revision `1792887617858:2b0e7620:81`. The test used a 1024 × 796 window.

A third windowed probe on the same revision pointed the staged node at
the physical LAN's existing Logs page (page 13, type 0x26). The dispatcher
at `0x10006c720` selected the Logs controller. Its Create at `0x100062fd0`
registered `logscreen_log 0` with draw callback `0x100062ca0`. Entering
the node with entry −1 restored Guest at level 10 and preserved the page
ID and widget registrations. The existing row reached its draw callback
again during the next 12 app frames. This run also used a 1024 × 796 window.

Standalone retains Files and computer Logs on the same physical LAN
connection. The `lan-main-server-contract` and `lan-log-server-contract`
journeys enter the page-less node from authenticated views. They check an
unrelated due event, pixels from the retained view, and removal on entering a
hub. The Files journey checks paired row access logs. The dedicated Logs
journey repeats the transition after reopening the save.

The Linux no-entry branch in `ConnectClick` (`0x08076590`) also preserves
an active Console because it skips the page dispatcher. Its
`ConsoleScreenInterface::Update` (`0x08093100`) owns the delayed command
queue. These paths were read at revision `1792877132011:0c9fe5fc:3`.
Standalone retains the Console on the same LAN connection. The
`lan-main-server-contract` case leaves an authorized Console during a
delayed delete, checks its visible output, and verifies that the command
clears the physical Files bank while the active node and Guest state stay
in place. It posts Exit on the retained Console, advances through a second
page-less hop, and checks that the command opens the disabled Guest menu.

##### File Copier on the staged kind-7 page

The Linux row callback `0x0809af70` and macOS callback `0x100057da0`
check the physical computer's running Firewall before looking up the row.
The gate uses the device state independently of node kind and security level.
An allowed occupied row logs file access and passes the bank and memory
index to the selected task. The macOS dispatcher at `0x10008eae0`
offers the target to that task, then clears the selection.
Ghidra revisions `1792877132011:57ded7a6:28` and
`1792887617858:2b0e7620:3`.

A windowed macOS run reopened the same staged LAN. At Guest level 10,
with no running Firewall, its first file row bound File Copier to the
LAN's physical bank and added a paired access log. The debugger advanced
the native copier at `0x10007cc70` to destination selection and passed
the gateway bank to the native target dispatcher. The copier added one
file with matching metadata and preserved the source and the Guest
principal.

For the denial check, the debugger made one security slot report an
enabled, non-bypassed Firewall. Clicking the same row left a new copier
selected with no source. It added no access log or file. The evidence
covers the borrowed page's actions after its assigned entry.

##### Administrator wake with no entry page

The macOS monitor at `0x1000e9a10` reads the active node's kind and tests
it against `0x100a0`, a mask for kinds 5, 7 and 16. This matches the Linux
monitor at `0x081194f0`. In a windowed macOS run the probe reopened the
staged checkpoint and set the target's entry ID to −1. With the kind set to
2, native Connect made the target active as Guest at level 10 and left
the router page open. A monitor update kept pursuit dormant. The debugger
then restored kind 7 on the same active node. The next monitor update
entered alert and armed a deadline while the router page stayed open.
A second update before that deadline kept the same timer. The control
isolates the kind check from screen dispatch on a staged node.

A read-only recheck of macOS Connect at `0x1000314b0` found that it applies
the node change at `0x1000e8c80` and trims the staged route before the
entry-ID check. Only an assigned entry reaches the remote page dispatcher
`0x10006c720` and closes LAN View through `0x100033480`. The monitor's
kind check is independent of both calls.

Linux `ConnectClick` at `0x08076590` also skips remote and local screen
dispatch when the selected node's entry ID is −1.
`LanMonitor::SetCurrentSystem` at `0x0811a030` changes the active node and
calls `RemoteInterface::SetSecurity` at `0x080aec60`. The setter writes only
the principal name and security level.
`PasswordScreenInterface::Create` at `0x080a9420` registers the title and
field. `CodeButtonDraw` at `0x080a9990` masks the field using its widget.
The authentication menu, cypher and voice Create routines at `0x0809b8c0`,
`0x08096b40` and `0x080b7e20` also bind their title draws through widget
registration. The no-entry branch leaves these registrations in place.
These were static checks at revision `1792877132011:0c9fe5fc:3`.

Standalone keeps drawing the registered authentication menu and children
on the same LAN connection after this transition. Log-server, modem and
terminal prompts and both high-security server challenges remain active as
described below. Resetting to the router retires the challenge and its tool
target. The lock journey checks the retained dialog's title and its inactive
commands after leaving the controller.

Standalone records the no-entry File Server as `file-server` in body 135.
`PublicServicePage` uses `public-service.lan-router.view.file-server`
and keeps the previous page. The existing `world.lan-pursuit` rule receives
the sensitive-node flag on the next admitted update. The status-node check
stages and enters the node, then reopens the saved topology in a fresh
process. [Standalone contract](../content/authentication.md#saved-lan-file-server-without-an-entry-page)

##### Retained welcome controls

At Linux revision `1792877132011:0c9fe5fc:3`, entry ID −1 in
`LanInterface::ConnectClick` (`0x08076590`) leaves the existing
MessageScreen and its OK widget registered. `MessageScreenInterface::Click`
(`0x080a59e0`) reads the saved next-page ID and address from the
widget. Return (`0x080a5890`) reads the next-page ID and computer from
the visible screen. `RemoteInterface::RunScreen` (`0x080ae120`) checks the
physical computer. The native callback can dispatch the old page's
destination after an internal hop on that computer.

The log-server welcome's destination is the password page configured by
`LanGenerator::GenerateLogServer` (`0x081279e0`). The password page's
visibility check (`0x080a93a0`) looks for its message widget.
`PasswordScreenInterface::Update` (`0x080a98e0`) tests the connection and
the displayed page's password. On a match, `NextPage` (`0x080a9780`) sets
Admin at level 1, writes the accepted-password entry to the page's
computer and dispatches the configured Logs page. `LogScreen::GetTargetLogBank`
(`0x0810f690`) resolves target 0 through that page's computer. None of
these calls changes the current LAN node or trims the staged path.

The same password update runs if the hop follows creation of the prompt.
Connect leaves its field registered. `PasswordBreaker::SetTarget`
(`0x080d6810`) captures the field identity, password and difficulty.
`Tick` (`0x080d64e0`) looks up that field before each unit of work and
retires on a missing widget. A page-less hop leaves both the entered
caption and target intact. On completion Tick starts the field reveal,
records the access code and retires the task.

`LanGenerator::GenerateTerminal` (`0x08127c90`) assigns the welcome to the
node's entry, the password prompt to the welcome's next page and the
access-granted message to the prompt's next page. The retained welcome
therefore still opens that terminal's prompt. `LanGenerator::GenerateModem`
(`0x08127150`) assigns the prompt directly to the node's internal entry.
It points to the same status message used for direct dialling. The
configured messages follow successful password entry on the same computer
even when Connect has moved the active node. These reads used Linux
revision `1792877132011:0c9fe5fc:3`.

The main-server and authentication-server welcomes open their configured
high-security menus. `HighSecurityScreenInterface::SystemClick`
(`0x0809c0e0`) dispatches the selected child on the same computer.
`Create` (`0x0809b8c0`) takes the returned permission from the previous
child page. `ProceedClick` (`0x0809bf40`) checks the child levels and can
dispatch the configured next page. `GenerateAuthentication` (`0x081284f0`)
points both children back to that parent and the parent at its lock dialog.
`Decypher::Tick` (`0x080bc680`) reads the active remote cypher interface.
Because the hop leaves that interface in place, the tool can finish its work.
`CypherScreenInterface::ProceedClick` (`0x08096ed0`) returns through the
cypher's owning computer. The lock dialog scripts (`0x0805da30`, `0x0805d7b0`)
still check the active node's kind before changing any locks.

`GenerateMainServer` (`0x08127f30`) points the password and voice children
back to the same parent. `VoiceAnalysisScreenInterface::FinishVoicePlayback`
(`0x080b8410`) compares the sample with the owning computer's administrator.
`ClickAccess` (`0x080b84e0`) uses the result from that interface, sets
Admin at level 1 and follows the configured next page. A hop without a
new page preserves the voice interface and its result. The parent grants
`Valid` and dispatches the main menu. `MenuScreenInterface::Create`
(`0x080a4830`) uses the grant to admit Files at level 3 and Logs and Console
at level 1. The callback (`0x080a5060`) dispatches the encoded page on the
owning computer. The [service return](#closing-retained-main-server-services)
also uses the same computer after a later hop clears the grant.

Standalone lets the retained log-server welcome start a new password
challenge on the same connection. `PublicServicePage` handles OK and
Return. `GameSession` keeps the retained log server separate from the
active node and commits the password log with the existing `logs.read`
grant. An open log-server password prompt keeps its field and task binding
across the same hop. The log-server journey completes a targeted Password
Breaker after the hop, uses direct password entry after reopening the save,
and checks rejected passwords, failed page preparation and departure.
The terminal journey checks Return on a retained welcome and completion of
an open prompt after reopening the save. The internal modem journey keeps
the original dial-up code key and reveals the saved number and note. Both
check a retained task target, the physical log and the unchanged staged path.
The authentication-server journey follows a retained welcome and then
completes a password and a targeted Decypher across two page-less hops.
The new lock dialog leaves the staged path and lock slots intact. The main-server
checks cover a retained welcome, Password Breaker, a voice sample that finishes
after a hop, and an accepted voice result used after another hop. The default
grant opens Files, Logs and Console without changing traversal. The selected
level-2 grant opens Files and denies Logs and Console. The native findings
here come from static inspection.

##### Closing retained main-server services

On Linux revision `1792877132011:0c9fe5fc:3`, the Files Close callback
(`0x0809b360`) reads the saved next-page ID and computer from the button.
Logs Close (`0x080a4420`) reads them from the displayed page. Both follow
the configured destination through `RemoteInterface::RunScreen`
(`0x080ae120`) with the same physical computer even at Guest security.
The main server assigns both returns to its main menu.
After a page-less hop, creating that menu reads Guest security level 10,
which exceeds all three service thresholds. The dedicated log server's
return ID is −1. Close leaves that page in place.

The pinned macOS program at revision `1792887617858:aebc3458:3` has the same
Close paths at `0x100057c10` and `0x1000626d0`. Both use the dispatcher at
`0x10006c720`. Logs checks for −1 before dispatch. The node setter at
`0x1000e8c80` writes Guest at security level 10, and Connect at `0x1000314b0`
skips page dispatch when the new node has no entry. These checks are static.

On Linux, `MenuScreenInterface::Create` (`0x080a4830`) registers a movement
for each row and icon through `EclRegisterMovement` (`0x081788e0`).
`EclUpdateAllAnimations` (`0x08178a20`) resolves those movements by widget
name and applies them on the UI clock. It reads no remote security level.
The no-entry branch of `LanInterface::ConnectClick` (`0x08076590`)
leaves the registered widgets in place. The macOS menu Create at
`0x100063c80` registers the same row and icon movements, and Connect
at `0x1000314b0` preserves the widgets on the same branch.

Standalone allows Close on retained Files and main-server Logs, then builds
the original server's menu with disabled service rows and no authenticated
principal. The LAN journeys check both returns, their unchanged node and
connection, and Close on the dedicated log server. A retained menu finishes
moving its registered rows and icons after the hop. `lan-main-server-contract`
enters a page-less node during that movement and checks the settled row,
icon and rendered caption at Guest security. Already registered menu
callbacks have a separate lifetime from new menu registration. Native menu
selection (`0x080a5060` on Linux and `0x100063bc0` on macOS) dispatches
the encoded page for the physical computer. Linux Files targeting
(`0x0809af70`) checks Firewall, Logs targeting (`0x080a4240`) checks Proxy,
and Console updates (`0x08093100`) can run queued commands.

###### Selecting a retained main-server menu row

A windowed macOS 1.6.9 run reopened a private New Game save and dialled
its generated LAN. The 1024 × 768 window used SDL creation flags `0x2`.
The debug copy kept the retail `__TEXT,__text` section byte for byte.
The test staged an adjacent node as kind 7 with entry −1. It set Valid
at security level 1 and opened the physical LAN's main-server menu, page
35, through `0x10006c720`. This setup isolates menu lifetime from the
authentication challenge.

For each row, native Connect (`0x1000314b0`) entered node 15 from router
17 and restored Guest at security level 10. The test looked up the same
row object after 12 app frames and invoked its registered callback
(`0x100063bc0`). Files opened page 32, Logs opened 33 and Console opened
34. Each kept node 15 and Guest/10. Recreating page 35 at the end
registered three rows with null click callbacks. Revision
`1792887617858:aebc3458:3`.

A repeat sampled the two physical log banks immediately before and after
each retained menu callback. Opening Files and Console added one entry to
each bank. Opening Logs left both banks unchanged.
A menu created at Valid/2 registered only the Files callback. The hop
preserved that callback and the disabled Logs and Console rows. The Console
constructor's page setup (`0x100050c50`) queues the active interface name
through `0x10004d150`. The Guest reset (`0x10006c3a0`) supplies `Guest`.

The probe also opened Files as Valid before entering node 15. After the
hop, the first row kept its callback (`0x100057da0`). With the Firewall
inactive, invoking that row at Guest/10 appended one entry to each of
the physical LAN's two log banks. Files stayed open. Standalone checks the
physical Firewall and records the row through the active access-log behavior
while the registered Files page still belongs to that LAN main server.

The same windowed setup opened Console while Valid and queued `exit`
through its Post callback (`0x10004cb00`). Connect switched to node 15
before the next app frame. The Console controller and its pending queue
survived the hop. Subsequent frames ran the command and returned to the
Guest menu with node 15 still active.

A second windowed check submitted `exit` only after Connect reset the
player to Guest/10. The same Post widget and callback queued the command.
Normal app frames ran it and registered a fresh menu with all three
service callbacks disabled.

Another windowed run queued `delete` in USR before the same hop. The
fixture disabled the Proxy and used the LAN's inactive Firewall. The
Console controller and queue survived Connect with all ten file entries
intact. The probe invoked caption completion (`0x10004d130`) and Console
Update (`0x1000512d0`) directly, waiting for each native deadline.
Delete All (`0x10004de30`) cleared the physical Files bank from ten
entries to zero. The Console stayed open at Guest/10 on node 15.

Standalone runs retained Console callbacks through the existing
`org.hackerelite.base:world.console` behavior on the physical LAN. The
Console queue and its UI deadlines belong to `ConsolePage`. A queued
Exit rebuilds the main menu at Guest security. Desktop opens each enabled
retained menu row against its owning node and current LAN connection, using
the original permission mask and the current Guest identity. The LAN
main-server journey checks all three entries, paired log writes for Files
and Console, the Guest Console caption and the disabled replacement menu.

###### Targeting tools from retained Files and Logs

Two more windowed macOS runs opened the registered Files or Logs page as
Valid and selected a native tool before entering node 15. The Files row
callback (`0x100057da0`) sent the physical Files bank and memory slot 0
to File Copier and added a paired access log. The Logs row callback
(`0x100062780`) sent the physical log bank and slot 8 to Log Deleter.
The Files fixture had no active Firewall and the Logs fixture disabled
the Proxy. Both callbacks used the task dispatcher (`0x10008eae0`), cleared
the selected task and kept the registered page and Guest/10. Revision
`1792887617858:aebc3458:3`.

Standalone runs the existing tool preparations from these retained
controllers, with Firewall and Proxy admission and the original bank
scope. The LAN journey copies the same file data to the gateway and
checks Log Deleter's change to the visible entry and its original copy.

#### LAN modem dial-up

In the pinned Linux x86 reference above, `LanGenerator::GenerateModem`
`0x08127150` registers an unlisted `VLocationSpecial` that points to the LAN
computer. It copies a supplied number starting with 0 or formats ten random
digits as a dial-up number. It adds kind `0x0b` with a difficulty-200
PasswordScreen as its internal entry and a status MessageScreen as its password
destination. The location stores that status screen and the modem node index
separately. The challenge uses the supplied security class's password source.
Both direct dialling and password acceptance open the same MessageScreen.
Its body reveals over 2,000 ms through `MessageScreenInterface::Create`
`0x080a5400`.

`Connection::Connect` `0x08120520` retains the dialled location in the route
and resolves it through `VLocation::GetComputer` for the physical log bank.
Relay logs retain the next location's address. `LanMonitor::BeginAttack`
`0x0811a070` initializes the staged path at the class-9 location's stored node.
It calls `LanComputerSystem::IncreaseVisibility` `0x08117c20` with level 2.
That function raises the node's field at offset `0x10`, which
`LanComputerSystem::Save` `0x08118410` writes. Those reads used saved revision
`1792877132011:57ded7a6:8`.
`RemoteInterface::RunNewLocation` `0x080aed20` opens its stored screen and checks
running and same-company access against the owning computer.
`LanInterface::ConnectClick` `0x08076590` instead opens the selected node's
entry screen. `LanInterface::CancelClick` `0x08076400` reruns BeginAttack, opens
that entry screen and reopens LAN View. The shared PasswordScreen accepts the
raw caption, sets Admin/1 and appends the accepted-password log.

`Agent::AttemptMission_TraceUser` `0x08100200` looks up the source location
from the suspicious log and passes the resolved computer's bank and canonical
IP to `LogBank::TraceLog` `0x0811bd70`. TraceLog does the same when it follows a
relay. Its recorded destination comparison remains an exact string comparison.

The [standalone contract](../content/authentication.md#lan-dial-up-entry) uses
captured topology, original status copy, and an explicit dial-up address for
the modem's remembered code. [Generated modem layouts](#generated-lan-modem)
use the same location and password contracts.
`lan-modem-contract` exercises direct Links and map entry, offline/private
admission, both password screens through the shared computer, physical logs,
and saved modem visibility after reopening. It checks the status reveal
on direct dialling with and without LAN View and after the modem password.
A trace fixture covers resolving a dial-up source.

#### LAN terminal entry

Read-only decompilation in the pinned Linux x86 reference used saved revision
`1792877132011:57ded7a6:3`. `LanGenerator::GenerateTerminal` `0x08127c90` adds
kind 4 with a company-titled welcome screen, a PasswordScreen and an
access-granted screen. The welcome points to the password screen. The password
screen stores difficulty 75 and chooses the easy, regular or complex password
source as the security argument is 1, 2 or another value. On acceptance its next
page is the company-titled success screen. `LanMonitor::Update` `0x081194f0`
does not include kind 4 in the active-node wake conditions.

`MessageScreenInterface::Create` `0x080a5400` reveals the message over 2000 ms.
`ReturnKeyPressed` `0x080a5890` and `Click` `0x080a59e0` follow the same next
page. [PasswordScreen acceptance](password-administration.md#live-bank-administration)
sets Admin/1 and appends the password evidence. On work completion,
`PasswordBreaker::Tick` `0x080d64e0` gives the CODE to the Player under the
remote location set by `Connection::Connect` `0x08120520`.

The [standalone terminal](../content/authentication.md#captured-lan-terminals)
uses the shared selected password and log rules with an original English
welcome and success message. `lan-terminal-contract` checks the caption
reveal, click and Return, node-local passwords, Admin/1 scope, the physical
log and fresh-process restore. The [level-zero terminal layout](#four-terminal-lan-creation)
and [subnet layout](#lan-spoof-and-subnet-access) use the same password contract.

#### LAN authentication and lock controls

Read-only decompilation of the pinned Linux x86 reference used saved revision
`1792877132011:57ded7a6:3`. `LanGenerator::GenerateAuthentication`
`0x081284f0` adds kind 8 with a welcome, a password/cypher parent and a lock
dialog. The child difficulties are 150 and 180. The requirements are added
in password then cypher order. The password source follows the generator's
security argument. `LanGenerator::GenerateLock` `0x08126c30` adds kind 9,
sets the primary lock field at offset 0x24 to 1 and installs a `MessageScreen`.
An admitted lock entry reveals its body over 2,000 ms on the shared message
screen. The standalone lock journey exercises that reveal with an authored
note after opening the lock and entering it from LAN View.

`LanMonitor::IsAccessable` `0x08119ad0` rejects a target kind-9 node when
its primary field is 1. Both `ExtendConnection` `0x08119ec0` and the link stage
of `LanProbe::Tick` `0x080c9910` use the eligibility check. The probe's system
identification stage can still identify the lock. `LanInterface::SelectSystem`
`0x08077fe0` only attempts extension for a node outside the path. The confirm
handler checks that the selected node is already in the staged path. In
revision `1792877132011:57ded7a6:8`, inspecting a visible kind-8 authentication
server takes the marker index from the first slot at offset 0x24. The other
two slots affect commands and reverse lookups. Inspecting a visible kind-9 lock
scans all three controller slots on kind-8 authentication servers and both
slots on kind-10 isolation bridges. It builds a marker for each controller
that refers to the clicked index. `LanBackgroundDraw` `0x08076ee0` draws
those markers without testing the controller's discovery level. Standalone
uses its map outline for the relationship. The lock and bridge journeys
check both controller kinds and that a hidden controller remains unavailable
for selection.

`DialogScreenInterface::ScriptButtonClick` `0x08098820` invokes Script80 or
Script81 before returning to the same dialog. Both resolve the current kind-8
node and up to three lock indices from its offsets 0x24, 0x28 and 0x2c.
Script80 `0x0805da30` writes 1 at target offset 0x24 for the first and second
slots and at 0x2c for the third. It reopens the LAN View if any of the three
indices is in the staged connection. Script81 `0x0805d7b0` writes 0 at
target offset 0x24 for each present slot. These actions display confirmation.
The node remains current and the staged path is retained.

In Linux revision `1792877132011:0c9fe5fc:3`, `ConnectClick`
(`0x08076590`) changes the active node before checking the entry page.
Entry ID −1 leaves the lock dialog registered. Both scripts check for
kind 8 before reading its lock slots or showing confirmation.
`lan-locks-contract` enters an unassigned File Server from the granted
dialog, checks that both controls still draw and activates them. The
locks and route stay in place. Returning to the server shows its
welcome and requires a new grant.

The [standalone lock contract](../content/authentication.md#captured-lan-authentication-servers-and-locks)
uses the shared high-security parent and selected password/cypher providers.
`world.lan-locks` owns the slot changes and reports an affected path.
C++ validates the grant, target slots, topology and publication, and opens
LAN View for that outcome. The new English labels use the existing status
controls. `lan-locks-contract`
exercises the scoped password and Decypher work, the blocked path and probe,
selected default/replacement lock effects, failed publication and fresh-process
reopen. [Level-zero generation](#level-zero-lan-lock-layouts) uses the same
node state and control path.

##### Third authentication lock on the staged path

The macOS Enable and Disable scripts at `0x100016cf0` and `0x100016f50`
use the primary word at `+0x28`. Enable writes to `+0x30` for the
third slot, corresponding to Linux `+0x2c`. Both leave the separate
macOS word at `+0x2c` intact. Ghidra revisions
`1792877132011:0c9fe5fc:3` and `1792887617858:aebc3458:3`.

A windowed macOS probe staged three distinct lock references on an
existing authentication server. The debugger reopened the save, staged
the existing wires, and invoked the scripts directly. Only the third
lock was in the route. Enable set the first two primary flags and the
third auxiliary flag. The third lock stayed accessible, LAN View opened,
and both the active authentication node and staged route stayed in place.
Disable cleared all three primary flags. The distinct secondary words
and all slot references survived reload.

`lan-locks-contract` checks the third-slot route on its own before the
existing first-slot case. It exercises the standalone controls and
reopens the saved flags.

#### Generated LAN layout dispatch

`WorldGenerator::GenerateLAN` `0x08155110` resolves the company and caps its
security-derived level at four. An unknown company returns null. The caller
paths include ordinary company/computer generation and the ARC, Arunmor and
Darwin initializers. `LanGenerator::GenerateLAN` `0x0812d5c0` creates an
unlisted TYPE 0x40 computer, adds Proxy and Monitor at level five, and registers
the computer before generating the topology. File capacity and Data, background
logs and the admin record follow topology generation.

`LanGenerator::GenerateLANCluster` `0x0812d2f0` dispatches levels zero through
four. It links a router to the cluster input and, for levels zero and one,
links a main server to its output. It draws one of four rotations before merging
into the computer. `GenerateLAN_Level0Cluster` `0x0812a3b0` chooses one of seven
layouts with a single initial draw. Choice zero builds a hub and four terminals,
then chooses the output terminal. Other choices include authentication and
locks, isolation bridges, a modem, or a terminal with valid-subnet references.
`LanMonitor::IsAccessable` `0x08119ad0` requires the current spoof ID to match
one of the saved subnet references when a node has them. The absence of the
matching ID blocks both path extension and link probing.

#### Four-terminal LAN creation

The level-zero choice-zero branch puts the hub at (10, 100), then four terminals
at y=200 with x values 10, 60, 110 and 160. Each terminal draws its easy
password before its scan threshold. The hub's four links draw before the
output-terminal selection. `GenerateLANCluster` adds the router at
(-60, 0) and the main server 70 right and 120 below the chosen output. The
main server draws its easy password before its scan threshold. The router
starts known and all other node and link visibilities start at zero.
`LanCluster::Rotate` `0x08125b10` applies zero to three quarter-turns
around (110, 200).

The computer merge overload at `0x08125c80` preserves the node objects in
sparse-index order via `LanComputer::AddLanSystem` `0x08118ac0`. It recreates
each link in that link's original order via `LanComputer::AddLanLink`
`0x08118a30`, drawing its final probe threshold. The temporary thresholds
from `LanCluster::AddLanLink` `0x08126020` consume RNG before rotation.
The standalone factory saves the [shared entrance and exit link anchors](session-start-date.md#generated-lan-entrance-and-exit-anchors)
through the existing LAN View offset fields.

<a id="level-zero-node-positions-and-anchors"></a>

The GOG Linux x86 `GenerateLAN_Level0Cluster` `0x0812a3b0` receives
a 200-by-200 section from the top-level and composite callers at
`0x0812d2f0`, `0x0812cad0` and `0x0812b320`.
Choice zero spaces its terminals by one quarter of that width, including
in the upper-tier chain. The four binary32 hub anchors are (0.2, 1),
(0.4, 1), (0.6, 1) and (0.8, 1), with (0.5, 0) at each terminal.
The immediate operands at `0x0812a702`, `0x0812a73e`, `0x0812a77a` and
`0x0812a7b6` establish the stored fractions. The other six choices supply
their own ordered anchors to `LanCluster::AddLanLink` `0x08126020`.
The default `org.hackerelite.base:world.lan` publishes these nodes and
wires through the existing `lan_node` and `lan_anchored_link` hosts.
The factory vectors cover all seven layouts, all four final turns, and
anchors on sections turned before the outer graph. The composite
origins and links joining sections remain separate geometry work.

Disassembly of `LanGenerator::GenerateLAN` shows truncate-mode `FISTP` at
`0x0812d76f`, `0x0812d7ae` and `0x0812d88f` for capacity, file count and
size. After the topology, it draws normal capacity (100, 40), normal count
(10, 5) and ordered records with normal size (6, 4), type, name suffix,
conditional compression and encryption. Background logs draw sources in
[address-tree order](#constructor-log-source-order). The complex admin
password follows the logs. The inherited
computer constructor starts the computer running, targetable and externally open.

The [selected factory](../content/world.md#selected-lan-creation) emits this
layout as a complete private candidate. `lan-factory-contract` compares node
placement, scan/probe thresholds, successive draws, password and file/log
records against independent vectors. It also covers the unavailable branch
outcomes, custom replacement, rejected emission and fresh-process inspection.
`lan-generated-entry-contract` dials the generated computer, uses LAN Scan
and LAN Probe on its undiscovered graph, and opens its terminal password
through the same Desktop controls used for saved LANs.

#### Level-zero LAN lock layouts

`GenerateLAN_Level0Cluster` `0x0812a3b0` builds the following clusters before
rotation. Each uses the hub as input and the lock as output. Coordinates, node
order and directed links are from the respective branch.

| Choice | Nodes in creation order | Links in creation order |
| --- | --- | --- |
| 1 | Hub (110, 100), lock (50, 200), authentication (150, 200) | Hub to lock, hub to authentication |
| 2 | Hub (10, 100), lock (190, 260), authentication (10, 240) | Hub to lock, lock to authentication, hub to authentication |
| 4 | Hub (10, 100), authentication (110, 100), lock (190, 100), terminal (10, 260) | Hub to authentication, authentication to lock, hub to terminal |

All three write the lock index to the authentication node's first slot at
offset 0x24. `GenerateLock` `0x08126c30` sets the primary field to 1. Both
nodes use scan difficulty 2. `GenerateAuthentication` `0x081284f0` calls
`NameGenerator::GeneratePassword` `0x0813fd80` before drawing its node threshold.
It draws from the native password array, retrying invalid indices. The
standalone [company factories](password-administration.md#company-and-lan-password-draws)
preserve the allocated extent and retry vacant slots. The choice-4 terminal
draws an easy password before its difficulty-1 node threshold. `GenerateLANCluster` `0x0812d2f0` places
the router 70 left and 100 above the hub and the main server 70 right and 120
below the lock. The shared rotation, merge, files and logs follow choice 0.

`lan-factory-contract` checks all four rotations of each supported layout,
node-local challenge and slot facts, and the final RNG state. Its replacement
sets different security levels and a third-slot reference. The check rejects a
non-lock reference and missing authentication state, and round-trips all
supported layouts. `lan-generated-entry-contract` uses a choice-1
candidate to exercise discovery, blocked traversal, scoped password and
cypher, and entry through the lock after disabling it.

#### LAN isolation bridge

Read-only reads of the pinned Linux x86 program at saved revision
`1792877132011:57ded7a6:3` map `GenerateIsolationBridge` `0x081277b0` to
kind 10 and a dialog with no credential gate. Its Enable and Disable buttons
dispatch `Script82` `0x0805d410` and `Script83` `0x0805d070`.
Both require the current node to be kind 10 on the active LAN. They read the
first and second lock indices at offsets 0x24 and 0x28. Enable writes 1 to
the first lock's primary flag and 0 to the second's. Disable writes 0 then 1.
In revision `1792877132011:57ded7a6:8`, `SelectSystem` `0x08077fe0` builds
distinct lock markers from those two offsets, before any command runs.
The standalone preview uses slot labels so it stays accurate with a replacement
rule. The bridge journey checks both markers before using Enable.
Invalid sparse indices are skipped. Each command tests the lock it closes via
`LanMonitor::IsInConnection` `0x08119310`.

On a match, `LanMonitor::BeginAttack` `0x0811a070` resets the path, current
and selected node, spoof ID and administrator pursuit to initial connection
state. The entry is the router or the dialled modem. The script opens the
entry screen and LAN View, then shows its confirmation. On no match, it only
shows the confirmation. The standalone [bridge rule and controller](../content/authentication.md#lan-isolation-bridge)
use those lock writes and the path-dependent reset, including clearing the
spoofed node. A dial-up reset preflights its modem password page.

At Linux revision `1792877132011:0c9fe5fc:3`, `LanInterface::ConnectClick`
(`0x08076590`) leaves the dialog registered when the destination's entry
ID is −1. `Script82` and `Script83` check the active node's kind before
reading lock slots, changing the path or showing confirmation. The bridge
journey enters an unassigned File Server, checks the retained controls and
activates both. The locks and staged path stay in place without a dialog.
Returning to the bridge makes its commands work again.

In `GenerateLAN_Level0Cluster` `0x0812a3b0`, choice 3 emits the hub (110, 100),
first lock (190, 200), second lock (110, 280), bridge (197, 273) and terminal
(10, 200) before rotation. Their scan difficulties are 1, 1, 2, 2 and 1.
The terminal draws an easy password before its threshold. The first lock
starts open and the second starts closed. Links are hub to first lock, first
lock to bridge, hub to terminal, terminal to second lock and second lock to
bridge, in that order. The outer cluster enters at the hub and exits at the
second lock. Rotation, merge and file/log construction follow choice 0.

`lan-factory-contract` checks the graph, draw order, four rotations and
fresh-process inspection. `lan-bridge-contract` discovers the live graph,
changes the locks in both directions, takes the alternate route, rejects a
stale path and checks selected replacement, failed publication and restart.
[Higher-level generation](#level-one-guarded-lan-layouts) uses the same bridge
and lock associations.

##### Bridge slots sharing a lock

Linux scripts `0x0805d410` and `0x0805d070` write the first slot, then the
second, then test path membership for the slot designated by the command.
The macOS handlers at `0x100017090` and `0x1000172b0` have the same order.
Ghidra revisions `1792877132011:0c9fe5fc:3` and `1792887617858:aebc3458:3`.

A windowed macOS 1.6.9 probe staged two references to the approach lock
on a saved bridge. It reopened the save, built the discovered approach
through that lock and invoked Enable. The second write left the lock open.
The path still reset to the router. After another save and reopen, Disable
on the same approach left the lock closed and reset the path again. The
reopened saves retained both references and the lock's auxiliary flag.
The probe supplied the altered references and invoked the native handlers
directly. The standalone bridge contract exercises the same two commands
through LAN View across a fresh-process reopen.

##### Connection trace during a bridge reset

In the same Linux and macOS revisions, `Script82` tests the staged path and
calls `LanMonitor::BeginAttack` when the first lock is on it. The Linux reset
helper `LanMonitor::ResetAll` at `0x08119420` clears the LAN path and
administrator state. The physical trace belongs to the player's connection.
On macOS, `LanMonitor::Update` at `0x1000e9a10` starts it by calling
`Connection::BeginTrace` at `0x1000f24f0` when the administrator reaches the
entry.

A windowed macOS 1.6.9 probe dialled the LAN through a relay, set the alert
timer to expire and ran the native administrator update to start the trace.
It set the trace cursor to the relay and invoked Enable directly. The LAN
returned to the router and pursuit cleared. The active trace, external route,
remote endpoint, cursor and deadline survived both the command and the next
LAN monitor update. The standalone bridge fixture forces the approach lock,
lets the administrator start a trace, then clicks Enable and checks the
same separation of LAN and connection state.

#### Generated LAN modem

In the pinned Linux x86 program at saved revision `1792877132011:57ded7a6:3`,
`GenerateLAN_Level0Cluster` `0x0812a3b0` choice 6 emits the first lock (10, 100),
bridge (10, 200), second lock (190, 200) and modem (110, 260), with scan
difficulties 1, 2, 2 and 2. The first lock starts open and takes the router
link. The second starts closed and links to the main server. The internal
links run from the first lock to the bridge, then from the bridge to the second
lock and to the modem in that order. The bridge holds the two lock indices
in that order.

`GenerateModem` `0x08127150` uses `GenerateValidMapPos` `0x08155fd0` after the
physical LAN's location is registered. With the choice-6 null number argument
it draws ten decimal digits from right to left and writes an initial zero
followed by four digits, a hyphen and six digits. It registers the unlisted
location against the physical computer, draws a regular password, and then
draws the modem node threshold. The standalone inherits the physical host's
display identity. The modem counts among saved locations for background log
source draws.

<a id="scaled-company-placement-and-modem-digits"></a>

In the pinned Linux program, both `GenerateModem` at `0x08127150` and
`GenerateValidMapPos` at `0x08155fd0` use `RandomNumber(int)` at
`0x08143e80`. The default company factories apply the
[Linux bounded conversion](session-start-date.md#bounded-draw-arithmetic-across-builds)
to the 593 and 314 coordinate bounds. Generated modem numbers use the same
conversion for each of the ten bound-10 draws. An authored modem with a
valid number still draws its coordinates and consumes no digits. Placement
visits land samples before applying the occupancy margin and retains
earlier aliases in the candidate's location pool.

The selected `world.lan` factory emits the location and the graph together.
`lan-factory-contract` checks all four choice-6 rotations, the location and
number draws, paired logs and saved inspection. It exercises a custom modem
and rejects missing, duplicate or mismatched locations. In
`lan-generated-entry-contract`, the Desktop dials the generated number, discovers
the bridge and stages an affected route. The bridge resets to the dialled
modem password page, and accepting the node-local password returns to its
status. The journey verifies separate relay and owning-computer logs, fresh
reopen, and rollback when the reset page cannot be prepared.

#### LAN Spoof and subnet access

Read-only inspection of the pinned Linux x86 program at saved revision
`1792877132011:57ded7a6:3` maps choice 5 in `GenerateLAN_Level0Cluster`
`0x0812a3b0`. It adds a hub (110, 100), three terminals (10, 166), (10, 232)
and (10, 298), then a terminal (170, 200) whose allowed subnet list contains
those three earlier IDs in order. All nodes have scan difficulty 1. Each
terminal draws an easy password before its threshold. The hub links to the
four terminals in order. The router enters at the hub and the protected
terminal leads to the main server. Rotation and merge use the common sequence.

`LanSpoof::BorderClick` `0x080cd220` selects the target tool.
`LanInterface::LanSystemClick` `0x08078fe0` first attempts selection, then
offers the visible node to the selected tool. `LanSpoof::SetTarget`
`0x080ccfc0` accepts an idle, failed or finished tool, starts a 300 ms move,
and initializes progress to 0 of 70 while retaining the phase. From idle the
first `Tick` `0x080cc980` enters the working state.
Later ticks clamp CPU work to the requirement and compare the installed
version to the target's difficulty. On success `SetCurrentSpoof` `0x08119270`
stores the node index. Failure and `RemoveInterface` `0x080cc350` leave the
previous identity alone. Subsequent ticks in the failed and finished phases
only check the connection. Selecting another node in either phase moves the
strip with its existing result. A fresh task is needed for another attempt.
`LanMonitor::ResetAll` `0x08119420` and
`BeginAttack` `0x0811a070` clear it.

`LanMonitor::IsAccessable` `0x08119ad0` rejects a restricted node if the
live spoofed index is absent from its list. That check applies to a new path
extension and the link stage of LAN Probe. In revision
`1792877132011:57ded7a6:8`, `LanInterface::SelectSystem` `0x08077fe0`
also reads the sparse list at node offset 0x30 and marks every valid slot.
`LanBackgroundDraw` `0x08076ee0` renders those markers at their saved
positions. Standalone underlines allowed nodes and keeps the markers distinct
from lock and controller outlines. The provider
`tasks.lan-spoof` owns the duration and result. The session holds the transient
identity and enforces the captured references. Body 73 stores the lists.
`lan-factory-contract` checks all four rotations and the draw order for all
seven choices. `lan-subnet-contract` checks the subnet preview, an unmatched
spoof, preserved results after retargeting, matched traversal and probing
with a fresh task, reset and a replacement that refuses the spoof.

##### Spoof across redials

Linux `LanSpoof::Tick` at `0x080cc980` and macOS at `0x100084330`
read the target slot and difficulty on the computer stored by SetTarget.
They test Player connection status during work and after the result.
The success setters at `0x08119270` and `0x1000e8cd0` write the raw
slot to the monitor. The new LAN uses that slot in its own subnet
predicate. Ghidra revisions `1792877132011:0c9fe5fc:4` and
`1792887617858:aebc3458:3`.

Two windowed macOS 1.6.9 runs used a private opening profile. The debugger
staged different difficulties at a slot shared by two LANs, exposed a
guarded node and its wire on the second LAN, and supplied 69 of 70 work units
on the first LAN. A disconnect and second LAN dial before the last unit
left the guard closed to traversal. The final unit succeeded on the first
LAN's difficulty, and the second LAN's subnet predicate at `0x1000e9020`
accepted the returned slot. With a public-server dial instead, the work
finished and published the slot while the monitor was inactive. The next
LAN dial cleared the slot and a later tick kept the finished result.
A tick while disconnected removed the strip in both runs.

`lan-subnet-contract` stages the two redials through the standalone
Desktop. Its final work tick uses the original difficulty, opens a
staged route on the second LAN when the guard accepts the ID, and keeps
the result without reapplying the spoof after the next dial. The
disconnected tick retires the tool.

##### Staged hops after a change of spoof identity

The Linux `ConnectClick` at `0x08076590` admits the selected node through
`IsInConnection`, then trims the path and dispatches its saved entry page.
Adding a hop through `ExtendConnection` `0x08119ec0` calls `IsAccessable`
and checks the current spoof. The same division appears at macOS
`0x1000314b0` and `0x1000e8ce0`. These reads used Linux revision
`1792877132011:57ded7a6:28` and macOS revision `1792887617858:2b0e7620:3`.

A windowed retail probe used a stock router, hub and subnet-restricted
terminal. The debugger exposed the existing links and invoked the native
Spoof target and tick routines. A successful spoof of an allowed node
survived a failed attempt on the router at a staged version of 0.5. The
terminal then entered the path. A new successful spoof of the router
made a fresh hop ineligible, and Connect still reached the staged terminal
as Guest at level 10. After native Back removed the hop, trying to stage
it again failed. The generated subnet fixture checks the successful
replacement, password gate and new-hop denial through the standalone UI.

#### LAN Force

In the pinned Linux x86 program at saved revision
`1792877132011:57ded7a6:3`, `LanForce::CreateInterface` `0x080c7e40`
registers the task window and `LanForce::BorderClick` `0x080c8970` selects the
tool. `LanForce::SetTarget` `0x080c8820` accepts a valid kind-9 lock on a
class-15 LAN while idle or finished. It accepts an already open lock, moves
the tool to the node in 300 ms, zeros work and sets the requirement to 100.
The requirement is independent of version and discovery parameters.

In Linux revision `1792877132011:57ded7a6:28`, `LanSystemClick`
`0x08078fe0` offers any visible node to `TaskManager::SetProgramTarget`
`0x080dbce0`. The setter invokes the selected task's void target method,
then records the last target task and clears the selection. It does this
even when `LanForce::SetTarget` declines a non-lock or a busy task declines
new work. Standalone records the submitted target separately from whether
work starts. The Force fixture clicks a visible hub, verifies that the next
lock click starts no work, then selects Force again and opens the lock.

<a id="lan-node-tool-selection"></a>
On Linux revision `1792877132011:0c9fe5fc:3`, the same dispatcher clears
selection even when the selected task expects a different kind of object.
`LanSystemClick` passes the physical LAN and node ID to the task manager
only for a visible node. `FileCopier::SetTarget` (`0x080c1be0`) needs a
DataBank to start a copy and a DataBank or mail record for the destination.
The macOS manager at `0x10008eae0` likewise remembers the target attempt
and clears the selected task after invoking it. Ghidra macOS revision
`1792887617858:aebc3458:3`.

The standalone LAN target handler checks node visibility once and completes
the selection whether or not a LAN tool accepts it. The Probe contract
selects File Copier and clicks a visible router. It checks that the tool
leaves selection, remains available and starts no copy. An undiscovered
node submitted directly to the session leaves the selection intact.

The Linux Force, Probe and Spoof target setters at `0x080c8820`,
`0x080ca360` and `0x080ccfc0` accept phase zero even when the task already
stores a LAN and target. Each setter replaces the node and zeros its work.
The first visible tick in `0x080c8250`, `0x080c9910` or `0x080cc980` changes
that pending target to phase one. At that point the setters decline a new
target. A non-lock offered to Force in phase zero clears its stored LAN
and node. The Force journey exercises cancellation and replacement before
the first tick, then checks that a click during work leaves the job on the
original lock.

The same setters can accept a target in finished phase 3. Their move
functions at `0x080c8530`, `0x080ca070` and `0x080cccd0` reposition the
widgets without replacing the caption or changing the displayed progress.
The setters reset the logical work and preserve the phase. The next visible
Force or Probe tick clears the target and returns to idle. Spoof keeps its
completed phase and checks the connection on later ticks.
The retail macOS 1.6.9 program `/macOS/Uplink` at revision
`1792887617858:2b0e7620:3` agrees on those completion transitions. Its
SHA-256 is `05d9fbee1da9aa4690354ceee20fc9c1d1df7a5103dab9568be6a7931994386c`.
Force and Probe tick at `0x100081690` and `0x1000824b0`. Spoof targets at
`0x1000840d0` and ticks at `0x100084330`.
After clearing its target, macOS Probe also selects itself through
`0x10008eac0`, the same setter called by its strip click at `0x1000821f0`.
Standalone follows Linux and requires the player to pick up the strip again.

`LanForce::Tick` `0x080c8250` works while the interface is visible. The first
tick changes the caption and enters the working phase. Subsequent ticks clamp
CPU work to the requirement and scale the strip to 120 pixels. A disconnected
player or invalid target during work retires the task. Completion clears
the primary node field at `+0x24`, leaves the other two words at
`+0x28` and `+0x2c` intact, and calls
`LanMonitor::SysAdminAwaken` `0x08119480`. The wake applies to a
dormant administrator and uses the same normal draw and time conversion as
[sensitive-node entry](#lan-administrator-pursuit). The next visible tick
clears the work and returns the tool to idle.

The [standalone task](../content/tasks.md#lan-force) uses the selected rule
and binds work to the live LAN connection. The wake starts the timer, and the
next admitted monitor update publishes the Desktop alert. `lan-force-contract`
checks both boundaries, the lock fields, traversal and RNG. It also checks a target
discarded before the reset, repeat forcing after the reset, close and
disconnect cancellation, replacement denial, wake failure and fresh-process
restore on a synthetic LAN.

##### Forcing a saved open lock

The macOS 1.6.9 target routine at `0x100081420` checks kind 9 and sets
the 100-unit requirement. Completion at `0x100081690` clears the primary
lock field at `+0x28` and calls the wake routine at `0x1000e9990`, which
arms an alert if pursuit is dormant. These reads used revision
`1792887617858:2b0e7620:3`.

A windowed retail probe dialled a generated LAN, launched Force and fed
its native target and tick routines from the debugger. The first tick
started work at zero. At 99 units the lock stayed closed and pursuit
stayed dormant. The final unit opened the lock and started the alert.
The probe disconnected and saved, then reopened in a fresh windowed
process and dialled the same LAN. The lock was already open, and Force
still took a full 100 units before starting a fresh alert. The auxiliary
lock field retained its saved value. The standalone restore fixture
checks the same open-lock operation through LAN View and task dispatch.

##### Force across a dial to another LAN

Linux `LanForce::Tick` at `0x080c8250` resolves the lock in the computer
captured by SetTarget. During work it checks the captured lock slot and
`Person::IsConnected`. The macOS tick at `0x100081690` reads the captured
computer too and checks the connection at `0x10013c370`. Completion clears the captured primary lock
and calls the global wake routine at `0x08119480` on Linux or
`0x1000e9990` on macOS. Ghidra revisions `1792877132011:0c9fe5fc:4`
and `1792887617858:aebc3458:3`.

A windowed macOS 1.6.9 run reopened a private profile with two generated
LANs. The debugger started Force on a closed lock, supplied 99 work units,
then invoked Disconnect (`0x10003cab0`) and dialled the second LAN
(`0x10003d1a0`) before the next work tick. One more unit opened the first
lock and armed pursuit on the second LAN. The second lock stayed closed.
The debug copy was ad hoc signed and had the same `__text` bytes as the
reference executable.

`lan-force-contract` exercises both dials through the standalone desktop,
holding the CPU clock at 90 work units across the change. Both LANs have a
lock with the same node ID. The final tick opens the original lock, keeps its
auxiliary flag and arms pursuit on the second LAN with the expected RNG state.
##### Force after leaving the LAN

In a second windowed macOS 1.6.9 run, the debugger followed the same
sequence and dialled a public server before the last work unit. Force
opened the original lock and armed the global alert with the monitor
inactive. The connected Player update at `0x10013ec30` can call the
monitor at `0x1000e9a10` on a public connection. The monitor processes
the HUD highlight and siren before checking whether a LAN is active.
Calling that update with a staged LAN View control highlighted it and left
the pursuit phase at Alert. Disconnect at `0x10003cab0` cleared the
highlight and left the phase armed. The next LAN dial at `0x10003d1a0`
called BeginAttack at `0x1000e8840`, which returned the phase to Dormant.
The dial calls BeginAttack before the destination's LAN type check, so
public dials also reset the phase. Linux `HUDInterface::AddUpgrade`
(`0x0806a5d0`) registers the button for the installed upgrade independently
of the current page.

`lan-force-contract` follows the public dial through the standalone
Desktop. It checks the original lock, armed state and RNG, then verifies
the rendered highlight and a single siren command on an admitted connected
update past the timer. The monitor stays in Alert until the next dial.
Disconnect clears the highlight and retires the remote page. The HUD control
stays registered and the opened lock remains open on the next LAN visit.

#### Level-one guarded LAN layouts

Read-only inspection of the pinned Linux x86 program at saved revision
`1792877132011:57ded7a6:3` maps the first three choices in
`GenerateLAN_Level1Cluster` `0x081289c0`. `GenerateLANCluster` `0x0812d2f0`
passes the origin (10, 100) and a 275 by 275 region, giving a rotation pivot
of (147, 237). The layout takes one draw from six choices. Table IDs give
creation order before the router and main server are appended.

| Choice | Nodes in creation order | Directed links in creation order |
| --- | --- | --- |
| 0 | Hub (146, 100), hub (10, 236), authentication (146, 315), lock (265, 315), terminals (146, 166), (146, 216), (146, 266) | 0→1, 1→2, 0→3, 3→2, 1→4, 1→5, 1→6 |
| 1 | Hub (146, 100), lock (10, 236), authentication (146, 236), lock (265, 335), isolation bridge (146, 335) | 0→1, 0→2, 1→4, 0→3, 3→4 |
| 2 | Hub (10, 168), authentication (78, 168), lock (146, 168), terminal (214, 168), terminal (146, 100), authentication (146, 236), lock (146, 304), terminal (78, 304) | 0→1, 1→2, 2→3, 2→4, 2→5, 5→6, 6→7 |

The router links to node 0 and the output locks are 3, 3 and 6 respectively.
All locks initially block traversal. Choice 0's authentication server controls
lock 3 and allows spoofed terminal IDs 4, 5 and 6. Choice 1's authentication
server controls lock 1 and the bridge switches locks 1 and 3. Choice 2's first
server controls lock 2. Its second server controls lock 6 and accepts only
terminal ID 3 as a spoofed subnet.

Node IDs with difficulty 2 are 2 and 3 for choice 0, 2 and 4 for choice 1,
and 5, 6 and 7 for choice 2. Other nodes and all links use difficulty 1.
`GenerateAuthentication` `0x081284f0` and `GenerateTerminal` `0x08127c90`
draw easy or regular passwords before node thresholds for difficulties 1 or 2.
The router and main-server constructors still receive difficulty 1. The
shared merge and computer contents follow the level-zero sequence.

`lan-factory-contract` checks these choices and the level-zero layouts with
four rotations each.
`lan-generated-entry-contract` probes choice 0, encounters its subnet guard,
matches the allowed subnet with LAN Spoof, satisfies the password and cypher
requirements and enters the unlocked output. Choices 3 and 4 use
[radio nodes](#lan-radio-traversal). [Choice 5](#level-one-terminal-dial-up-note) uses the same authentication
and lock rules.

#### Level-one terminal dial-up note

In the pinned Linux x86 program at saved revision `1792877132011:57ded7a6:3`,
choice 5 of `GenerateLAN_Level1Cluster` `0x081289c0` emits a hub (10, 100),
terminal (10, 304), authentication server (146, 100), lock (146, 236),
terminal (146, 304), and modem (214, 100). Scan difficulties are 1, 1, 2, 2,
2 and 3. Directed links run 0→1, 0→2, 0→3 and 3→4 in order. Node 0 is the
input and modem 5 is the output. The authentication server controls lock 3
and allows terminal 1's spoofed identity.

`GenerateModem` `0x08127150` fills the caller's number buffer after drawing
its map position and ten digits. The difficulty-3 modem draws a complex
password before its scan threshold. `HideData` `0x08126660` resolves the
node's secondary screen at offset 0x20, requires a MessageScreen, and appends
two newlines and the note. For terminal 4, `GenerateTerminal` `0x08127c90` has
already set this screen as the password destination. Choice 5 passes the
modem number as the note. This operation consumes no random draws.

The selected factory stores terminal 4's modem reference in body 74. Desktop
formats the number from the same dial-up location as direct entry and appends
it to the accepted terminal caption. `lan-factory-contract` checks the
topology, alias, complex-password draw and fresh-process inspection.
`lan-generated-entry-contract` follows the guarded path, checks the terminal
password gate and dials the number it reads from the status page.

#### LAN radio traversal

Read-only inspection of the pinned Linux x86 program at saved revision
`1792877132011:57ded7a6:3` shows that `GenerateRadioTransmitter` `0x08127020`
uses generic screen 0x25 and kind 0x0d. `GenerateRadioReceiver` `0x081269e0`
uses kind 0x0e and a status screen without a password. Choice 3 or 4 of
`GenerateLAN_Level1Cluster` `0x081289c0` writes a receiver frequency to the
terminal's post-password screen via `HideData` `0x08126660`.

`RadioTransmitterScreenInterface::FrequencyDraw` `0x080ab1f0` reads two
globals at 0x08205b08 and 0x0820687c with initial values 160 and 0. The four
tuning callbacks at 0x080ab0b0, 0x080ab0f0, 0x080ab150 and 0x080ab190
are coarse up, fine up, coarse down and fine down. Fine steps carry or
borrow across a whole GHz. Coarse steps preserve the fraction within the
band. Both controls clamp to 140.0–180.9 GHz. The macOS counterparts at
0x100068a60, 0x1000689f0, 0x1000689b0 and 0x100068940 use the same digits and
bounds. Click and Return start `ScriptLibrary::Script85` `0x0805ce60`. Its
scheduled caption delays sum to 3,100 ms. The final callback reads the current
tuning.

In revision `1792877132011:57ded7a6:8`, `Create` `0x080aab60` marks the
frequency control editable, but the only write references to the two tuning
globals are the four step controls. The display and match callbacks both read
those globals. Caption edits leave the frequency unchanged. The click callback at `0x080ab080` runs the transmit script
on every activation. The script advances from the displayed caption and
`GciTimerFunc` `0x08176570` appends a fresh timer with a deadline of
`SDL_GetTicks()` plus the requested delay. `GciMainLoop` `0x08176200` visits
the registered timers in list order after input and dispatches when the
current tick is strictly greater than the deadline. Each callback starts
the next positive delay from its actual dispatch tick. The macOS script
at `0x1000174d0`, timer registration at `0x1000a4790` and loop at
`0x1000a4820` use the same boundary. Checked at Linux revision
`1792877132011:57ded7a6:28` and macOS revision `1792887617858:2b0e7620:3`.
Standalone uses that dispatch boundary and retires callbacks when replacing
or parking the transmitter. [A node without an entry page](#radio-retained-at-a-node-with-no-entry-page)
keeps the transmitter active.

`RadioTransmitterScreenInterface::Connect` `0x080aa870` checks receivers
for an exact two-part match in physical-computer node order. A match calls
`LanMonitor::ForceExtendConnection` `0x08119e20`, which appends the node to
the route even if it already occurs there and raises its visibility to 2.
The forced path skips the wired extension and its subnet check. The
controller sets the current node, opens its status screen and closes the
local screen. A miss updates the transmitter status. The attempt consumes no
RNG and creates no wired edge. In LAN View, `ConnectClick` `0x08076590`
searches the path backward and removes steps after the last occurrence of the
selected node. Administrator pursuit uses `GetNodeIndex` `0x081192a0`, which
searches forward for the first occurrence of its current node.

A windowed macOS 1.6.9 probe at revision `1792887617858:2b0e7620:81`
staged route `20, 8, 9, 8, 9, 10` on a stock LAN. The debugger invoked
radio Connect twice for receiver 9 and used ordinary path extension for the
final wired hop. With the Player at node 10, it set the administrator to
following at node 9 with an expired timer. The monitor at `0x1000e9a10`
advanced the administrator to transmitter 8.
The standalone pursuit check supplies a route with the same repeated-hop
shape and checks the successor and timer draw.

A windowed macOS retail probe exercised the tuning handlers at both bounds.
It set two undiscovered receivers in a generated LAN to the same frequency
in process memory, then called `Connect` `0x100068fa0` directly. Both
receivers had valid status pages. The first occupied matching slot became
visible and its status page opened. The later match remained undiscovered.
The synthetic `lan-radio-contract` checks both bounds, carry and borrow,
fraction preservation and this ordering through the standalone UI.

The [standalone contract](../content/authentication.md#lan-radio) maps selection
to `world.lan-radio`. C++ uses an original transmitter panel and a single
waiting caption for the same delay. A hit closes LAN View and presents the
receiver status page. The synthetic `lan-radio-contract` covers the selected
factory, terminal gate, delay, cancellation, miss, replacement refusal,
invalid result and saved discovery. It checks that the HUD reopens the view
at the receiver and that a hit closes a view opened while the signal is
pending. The receiver uses `MessageScreenInterface::Create` `0x080a5400`,
which registers a 2,000 ms reveal for its body. Standalone uses the shared
status-page controller for the same duration, including authored notes. The
check verifies partial and complete captions, then enters the receiver again
through LAN View and checks that the reveal starts over. The route visits the
same receiver from two transmitters and checks Back and Connect at the second
visit. It also retunes during an in-flight signal, enters a subnet-restricted
receiver by radio and checks that discovery alone leaves its wired route gated.
The timer fixture stalls for 3,100 ms, then checks that the remaining
steps still wait and that the last callback waits past equality. With
updates one millisecond after each due time, a second activation at
100 ms resolves at 1,505 ms. A separate wired transfer between transmitters
checks that changing nodes retires the old callbacks.

At Linux revision `1792877132011:0c9fe5fc:3`, a miss in `Connect`
`0x080aa870` queues its caption through `EclRegisterCaptionChange`
`0x08178710`. `Script85` still sees the final signal stage for the
remaining callbacks in that timer pass. The idle handler calls
`EclUpdateAllAnimations` `0x08178a20` after `GciMainLoop` dispatches the
due timers. Standalone resets the signal stage at the end of its callback
pass. `lan-radio-contract` queues repeated activations at an unmatched
frequency, stalls past all their deadlines and checks that the miss stays
visible without restarting. A later activation still starts a fresh signal.

##### Radio retained at a node with no entry page

At Linux revision `1792877132011:0c9fe5fc:3`, `LanInterface::ConnectClick`
(`0x08076590`) changes the active node and trims the path before checking
the entry ID. An ID of −1 leaves both interfaces and the transmitter
widgets registered. `ScriptLibrary::Script85` (`0x0805ce60`) continues
its timer sequence if the transmitter status widget still exists.
`RadioTransmitterScreenInterface::Connect` (`0x080aa870`) checks the
physical LAN and current frequency independently of the active node.
A match appends the receiver to the staged path and dispatches its page.

A read-only replay of the pinned Linux x86 game staged a File Server in
slot 10 with entry ID −1. With the signal pending, the compiled wired
extension and Connect handlers entered node 10 on path `[0, 2, 3, 10]`,
reset authority to Guest at level 10 and left both interfaces and the
timer in place. `GciMainLoop` dispatched each of the 13 callbacks only
after its deadline. The harness supplied the clock, paused world updates
and recorded interface requests.

At 161.1 GHz, the final callback queued the miss caption and left the
path, active node and interfaces in place. In a second run, the compiled
fine-tuning handler (`0x080ab0f0`) changed the pending frequency to
161.2 GHz. The final callback appended receiver 5 to the same path,
requested page 25 and requested closure of LAN View. It left a later
matching receiver undiscovered. Both runs preserved the physical LAN
and wires and made no random draw.

The standalone `lan-radio-contract` checks both outcomes through the
staged File Server, including the retained tuner and overlay on a miss
and receiver page replacement on a hit. The replay uses a synthetic
entry ID and observes page requests. Stock entry through an assigned
File Server page remains open.

##### Radio reply after path retraction

Linux `LanMonitor::RetractConnection` (`0x081193b0`) removes the last
staged hop and selects the new tail. It does not write the active node.
The delayed transmitter callback `0x080aa870` resolves the receiver and
calls `ForceExtendConnection` (`0x08119e20`). That routine appends the
receiver to the path at dispatch time, without looking up or inserting
the transmitter. The callback then makes the receiver active and opens
its status page. Ghidra revision `1792877132011:0c9fe5fc:3`.

The standalone `lan-radio-contract` starts a signal, uses Back to retract
the active transmitter and stages a different wired tail. The pending
response appends the receiver after that tail and closes LAN View. The
fixture then stages and enters the next wired node through the receiver's
existing exit. The radio reply leaves all wire discoveries intact.

###### Linux radio reply with a restaged path

A read-only replay of the pinned Linux x86 game staged the same ten
node slots and eight wired edges as the standalone retraction fixture.
The compiled transmit script requested its first timer with the active
transmitter at node 3 and path `[0, 2, 3]`. Retract removed node 3
from the path without changing the active node. The wired extension
then staged terminal 1, yielding `[0, 2, 1]`.

The replay dispatched the successive callbacks requested by
`Script85` at `0x0805ce60`. The requested delays totalled 3,100 ms.
The final callback chose receiver 5 at 161.2 GHz, appended it to the
restaged path and left the later matching receiver undiscovered.
It reset remote security to Guest at level 10, requested the saved
receiver page on the same physical LAN, and requested closure of LAN
View. The compiled wired and Connect callbacks then reached node 6
via `[0, 2, 1, 5, 6]`. No wire or RNG changed.

A fresh process loaded the topology payloads written by the native
node and wire serializers. It recovered all positions, visibility
values, page IDs and directed wire slots, plus receiver 5's frequency
and terminal subnet. The replay adapts the game lookups, timer dispatch,
screen calls and file I/O. `lan-radio-contract` exercises the corresponding
Desktop transition, timing and saved topology.

##### Radio reply on a pursuit tick

Linux x86 Ghidra revision `1792877132011:0c9fe5fc:3` shows
`GciMainLoop` (`0x08176200`) invoking due timers before its idle callback.
`idle` (`0x08050d10`) calls `App::Update` (`0x0804dad0`), which
dispatches `Game::Update` (`0x0805ab80`) and its world update.
`Player::Update` (`0x08165760`) invokes `LanMonitor::Update`
(`0x081194f0`). The monitor compares its location to the active node
after the radio callback has entered a matched receiver. A timer at
exact equality remains pending.

A read-only replay of the pinned Linux x86 game staged the administrator
and Player at transmitter 3. The compiled `GciTimerFunc` at `0x08176570`
queued the final `Script85` callback for 1,250 ms. At equality with
the world paused, `GciMainLoop` retained the timer and pursuit stayed
in the following phase. At 1,251 ms, the loop dispatched the reply
before its idle callback. The reply took the Player to receiver 5
on path `[0, 2, 3, 5]`. The native pursuit update left the administrator
at node 3 with its original deadline. The next admitted frame also
kept the Player connected and pursuit in the following phase.

With the same staged timer and the world admitted at 1,250 ms, the
retail loop left the timer pending and pursuit marked the Player caught
at transmitter 3. The replay stops that branch at the mark. It supplies
the input and clock values and invokes compiled pursuit at the idle
callback when the staged world update is due.

Desktop dispatches its active radio page's timers before preparing the
world tick. The synthetic `lan-radio-contract` checks both equality
outcomes and the following phase after the due reply.

#### Default radio layouts

`LanGenerator::GetRadioFrequency` `0x08126460` on the same Linux x86
revision draws a whole-GHz value from 140 through 179. It repeats a draw
when the candidate is already in its list, then records the accepted value.
`GenerateLAN_Level1Cluster` at `0x081289c0` and macOS `0x1000ff2c0`
draw the fractional digit separately from 0 through 9.

<a id="scaled-lan-radio-channels"></a>

In the pinned Linux program, `GetRadioFrequency` calls
`RandomNumber(int)` at `0x08143e80` with bound 40 and adds 140.
`GenerateLANCluster` at `0x0812d2f0` starts one reservation list for the
whole graph and passes it to the nested constructors. The level-one and
upper-tier callers reserve the whole channel before the bound-10 draw.
The default scales portable 31-bit draws at both bounds and consumes
each rejected channel draw. The factory vectors include a retry and
compare the saved frequencies and final RNG state.

Choice 3 creates six nodes. It draws an easy terminal password and a
regular authentication password before creating the lock, transmitter and
receiver. The frequency goes on the only terminal, followed by four link
threshold draws. Choice 4 creates nine nodes. The authentication node's
regular password comes before the three terminals' complex passwords.
The receiver's frequency draws come next, then one draw with bound 3
selects a terminal in construction order. Eight link thresholds follow.
Checked in revisions `1792877132011:57ded7a6:28` and
`1792887617858:2b0e7620:3`.

In the GOG Linux x86 `GenerateLAN_Level1Cluster` at `0x081289c0`,
choice 3 links the entrance hub to the clue, authentication server and
lock in that order, then links the lock to the transmitter. The hub
anchors for the authentication server and lock are (0.3, 1) and (0.7, 1).
Choice 4 links the entrance hub to authentication, authentication to
lock, the entrance hub to the transmitter, the transmitter to the lock,
and the lock to the second hub. The last three links attach the clue
terminals to the second hub, at (0, 0.25), (0, 0.5) and (0, 0.75) on
the hub. The transmitter is available on the entrance side while the
clue terminals stay behind the lock.
[Saved graph comparison](session-start-date.md#radio-branches-behind-the-saved-lan-link-differences)

The default `org.hackerelite.base:world.lan` provider records all
12 ordered endpoint pairs and anchor pairs for those two choices.
LanCluster::AddLanLink `0x08126020` and Merge `0x08125c80` each draw a
link threshold in the existing order. Rotate `0x08125b10` applies
(1 − y, x) to both anchors and stores each result as binary32.
Nested sections apply their own turns before the whole graph turns.
The provider uses the existing `lan_anchored_link` host and saved
offsets.
[Level-one node positions and anchors](#level-one-node-positions-and-anchors)
The [opening replay](session-start-date.md#rejoining-after-the-fixed-service-lan-graph)
checks both radio sections nested inside a level-two LAN.

`lan-factory-contract` checks both layouts, all four rotations, all three
possible clue terminals, constructor RNG and fresh-process load.
`lan-generated-entry-contract` starts with the wired layout discovered.
The choice-4 journey enters the transmitter while the terminal lock
remains active. Both journeys open their locks with scoped password and
cypher access, read the terminal clues and follow the wireless paths to
the main-server gate.

#### Level-one node positions and anchors

Linux x86 `LanGenerator::GenerateLAN_Level1Cluster` `0x081289c0`
constructs all six layouts using the origin and dimensions supplied by
its caller. The main grid advances by the integer quotient of each
dimension divided by four. The pivot uses half the full dimension.
For a 275-unit section at (10, 100) this puts the middle column at
x=146 and the pivot at x=147. Fixed offsets from the grid position
the three-terminal branches, radio lock and right and bottom edges.
`LanCluster::AddLanSystem` `0x081264d0` stores the supplied x/y fields.

The top-level caller `0x0812d2f0` supplies (10, 100, 275, 275),
adds the router at the entrance minus (70, 100) and adds the main
server at the exit plus (70, 120) before rotation. The level-two and
upper-tier callers `0x0812cad0` and `0x0812b320`
supply both 275- and 300-unit sections. The 300-unit sections occur
in the middle of upper choice 1, in all three parts of upper choice 2
and in both level-one parts of upper choice 3.

The default `org.hackerelite.base:world.lan` uses those local
coordinates and the ordered binary32 anchor pairs from every
`LanCluster::AddLanLink` call in the level-one constructor. It passes
them through the existing `lan_node` and `lan_anchored_link` hosts.
Section translations and pivots inside the composite generators still
need comparison. `lan-factory-contract` checks all six choices at
both sizes, complete top-level positions at all four quarter-turns,
nested anchors, saved geometry and RNG. `lan-generated-entry-contract`
checks live guarded routes through the generated sections.

#### Default level-two layouts

On the pinned Linux x86 revision `1792877132011:57ded7a6:3`,
`LanGenerator::GenerateLAN_Level2Cluster` `0x0812cad0` draws one of four
choices. Choice 0 draws a level-zero section, adds its exit lock and main
server, and links them before drawing a level-one section. It adds an
authentication node at the level-one exit to control the lock and connects
both entrances to a new hub. Choice 1 draws level one first and level zero
into a temporary cluster. It rotates the temporary section three quarter
turns, then `LanCluster::Merge` at `0x081260b0` draws a fresh threshold
through `AddLanLink` for each of its links. The main server and two joining
links follow. macOS uses the same order at `0x100100e30` and redraws the
temporary link thresholds in `0x1001034c0`.

Choices 2 and 3 share one branch. For each
of three sections it calls `GenerateLAN_Level0Cluster` at `0x0812a3b0`,
adds a strength-3 guard lock and links the section exit to that guard.
It then adds a hub and a main server guarded by all three locks. The hub
links to the section entrances and the server, in that order. macOS uses
the same order in `0x100100e30` and `0x1000fe210`. The first two choices
pass strength 3 to
`GenerateMainServer` `0x08127f30`, which draws a complex password.
The latter choices pass strength 1, which draws an easy password. This
strength also sets the scan difficulty. The PasswordScreen difficulty
itself is always 500. `GenerateLANCluster` `0x0812d2f0` adds the router
after construction and rotates the graph. Level two already owns its main
server at that point.

The default `org.hackerelite.base:world.lan` provider uses the
following section origins and final pivots from `0x0812cad0`. The
macOS selector at `0x100100e30` also sends choices 2 and 3 through the
same layout branch.

| Choice | Sections at their origins | Other nodes before the final turn | Pivot |
| --- | --- | --- | --- |
| 0 | Level zero (0, 50), level one (250, 50) | Lock (100, 350), server (200, 350), authentication (600, 200), hub (200, 0) | (300, 150) |
| 1 | Level one (0, 0), level zero (325, 0) turned three times around (425, 100) | Server (600, 0) | (350, 150) |
| 2 and 3 | Level zero (0, 150), (250, 150), (500, 150) | Locks (150, 400), (400, 400), (650, 400), hub (350, 0), server (450, 0) | (350, 200) |

Every joining wire retains the ordered anchor pair passed to
`LanCluster::AddLanLink` `0x08126020`. Choices 2 and 3 use hub
anchors (0.1, 1), (0.3, 1) and (0.5, 1) for the three section
entrances. The first two binary32 fractions are immediate values
at `0x0812d025` and `0x0812d060`. Merging the turned section in
choice 1 retains its rotated anchors and draws a fresh threshold
for each link. The provider uses the existing `lan_node` and
`lan_anchored_link` hosts for the saved geometry. Modem map
positions are reserved until the topology is published.
[Recorded opening replay](session-start-date.md#rejoining-after-the-fixed-service-lan-graph)

`lan-factory-contract` checks coordinates, ordered anchor pairs and RNG
for all four choices at all four rotations. It also checks company sizes
20 and 29, the main-server challenge and saved topology inspection.
`lan-generated-entry-contract` follows all four routes through Desktop
starting after wired discovery. The parallel route checks bridge,
cross-branch authentication and subnet controls. The serial route checks
bridge switching and traversal across the merged sections. The remaining
routes use LAN Force to open each of three guards before entering the
main-server gate.

#### Multi-frequency terminal clues

On the pinned Linux x86 revision `1792877132011:57ded7a6:3`,
`GenerateLAN_Level3Cluster` `0x0812cac0` delegates to
`GenerateLAN_Level4Cluster` `0x0812b320`. Choice 2 builds three receiver
sections. Each receiver gets its own frequency through
`GetRadioFrequency` `0x08126460` and a separate tenths draw.
The choice formats the three values in section order into a single note.
`HideData` `0x08126660` attaches it to the selected terminal's
post-password screen.

The standalone terminal resolves its saved receiver IDs in authoring order
and displays each frequency on its own line. Body 77 retains multiple
references. The [LAN factory contract](../content/world.md#selected-lan-creation)
exposes ordered appends for authored layouts. `lan-radio-contract` checks
the three lines after authentication and tunes to the first one. The
session record check covers the legacy single reference and malformed
lists.

#### Default level-three and four layouts

On the pinned Linux x86 revision `1792877132011:57ded7a6:3`,
`GenerateLAN_Level3Cluster` `0x0812cac0` calls the same constructor as
level four, `GenerateLAN_Level4Cluster` `0x0812b320`. One draw chooses
among four layouts. Choice 1 discloses a modem number on a terminal and
places a lock on the modem route. Choice 2 uses three receivers and
three main-server guards. Choices 0, 1 and 3 pass strength 3 to
`GenerateMainServer` `0x08127f30`. Choice 2 passes strength 1. The shared
constructor adds the external router after the composite graph has a server.

Choice 0 in Linux `0x0812b320` and macOS `0x100101780` draws four
sections in order from levels one, zero, zero and one. The second and
fourth sections are each rotated three quarter turns and merged. A fresh
threshold is drawn for every link in each merge before any further
construction. After drawing the strength-3 main server, four links join
each exit to the next entrance or the server. The [controlled macOS replay](session-start-date.md#replaying-the-four-section-upper-tier-route)
matches both merges and the final link thresholds.

Choice 1 in Linux `0x0812b320` and macOS `0x100101780` appends three
level-one sections to the same graph. After the first section it adds a
strength-3 terminal at the exit. After the second it creates a strength-3
modem and a lock on the link to the section's entrance. The section's
exit leads to the main server. After the third it adds a strength-3
authentication server whose first lock slot controls the modem exit.
The entry hub links to the first and third entrances. The first
section's terminal holds the modem number.
The [controlled macOS replay](session-start-date.md#replaying-the-upper-tier-modem-route)
matches the branch with three different lower-level choices.

Choice 2 in Linux `0x0812b320` and macOS `0x100101780` builds three
temporary branches. Each starts with a receiver, draws a level-one
section and attaches a strength-1 authentication server to its exit.
The receiver draws its frequency after those two links. The first and
second branches rotate one and three quarter turns respectively. All
three redraw their link thresholds when merged. The entry hub leads to
two terminals and a shared transmitter. The first terminal holds the
three branch frequencies in order. Each branch's authentication server
controls a different main-server guard through its first lock slot. The
[controlled macOS replay](session-start-date.md#replaying-the-upper-tier-radio-route)
checks two nested modem layouts and one nested radio layout.

Choice 3 in Linux `0x0812b320` and macOS `0x100101780` draws a level-zero
section and two level-one sections. The third section is rotated three
quarter turns and merged, drawing one fresh threshold per link before
the main-server password and threshold. Three ordered links join each
exit to the next entrance and then to the main server. The
[company 24 replay](session-start-date.md#carrying-the-opening-trace-through-ordinary-companies)
matches the 89 recorded graph draws, including seven merge thresholds
and 20 final link draws.

The default `org.hackerelite.base:world.lan` provider uses the
section origins, fixed junction positions and ordered anchor pairs from
the GOG Linux x86 constructor at `0x0812b320`. The outer dispatcher
`0x0812d2f0` calls it directly for level four and through `0x0812cac0`
for level three. The section origins and turns below are applied before
the final graph rotation.

| Choice | Section origins in construction order | Temporary section turns | Final pivot |
| --- | --- | --- | --- |
| 0 | (0, 0), (325, 0), (550, 200), (800, 350) | 0, 3, 0, 3 | (600, 300) |
| 1 | (0, 50), (330, 300), (660, 50) | 0, 0, 0 | (500, 350) |
| 2 | (0, 100), (900, 60), (460, 500) | 1, 3, 0 | (610, 150) |
| 3 | (0, 0), (0, 275), (340, 275) | 0, 0, 3 | (320, 270) |

For choice 2 the receiver and authentication server in each temporary
branch turn around the center of that branch's 300-unit section, with
the interior and joining wire anchors. The existing `lan_node` and
`lan_anchored_link` hosts publish the resulting geometry.
`lan-factory-contract` checks all coordinates, ordered anchors and RNG
for each choice and rotation at both levels. It covers the upper
company-size cap and fresh-process restore of ordered frequency
references and server guards. `lan-generated-entry-contract`
walks each graph from discovered wiring to its main-server gate. The
four-section journey switches both isolation bridges and uses the allowed
subnets to traverse the terminal exits. The modem journey reaches the
clue and control on separate branches. It ends one connection, dials the
generated number and uses the previously opened exit in the new
connection. The three-branch journey tunes each listed frequency and
checks that the main server stays blocked until all three guards open.
The serial journey retains the first receiver in the path through the
second radio hop.

#### Ordinary-company LAN population

On saved Linux x86 revision `1792877132011:57ded7a6:3`,
`WorldGenerator::GenerateRandomWorld` `0x0815abb0` calls the ordinary-company
wrapper at `0x0815aab0`. Its `GenerateCompany` overload at `0x0815a770`
registers the company, creates public access, Internal Services and the central
mainframe, then calls `GenerateLAN` `0x08155110` once. The remaining
`size / 20` loop calls the access-terminal overload at `0x0815a610` before
creating the mailbox and finishing the company. The LAN wrapper returns null
for an unknown company. Otherwise it derives the level from the registered
size and calls the TYPE 0x40 constructor. ARC, Arunmor and Darwin also call it
from their specific initializers. `GenerateCompany_Bank` `0x0815a9a0` routes
through the same company constructor before creating its public bank server.
The generic mask-taking computer overload
at `0x0815a050` can call it for mask bit `0x40` after checking lower bits.

The default `world.companies` invokes selected `world.central-mainframe` after
Internal Services and company registration. Selected `world.lan` observes
that mainframe and the resulting RNG before the next company's draws.
[Financial initialization](financial-missions.md#selected-financial-preparation)
uses the same factories for bank companies. [Plot-company startup](#plot-company-opening)
calls both factories after mounted LANs. The opening keeps the kind-8 target
mask at 4.
[`company-world-contract`](../../tests/company_world.py) compares the shared
host order and RNG with explicit factory calls. It also checks replacements,
LAN decline, late child rollback and restore.
[`session-startup-contract`](../../tests/session_startup.py) checks the
ordinary Frontend path through the first saved population.

#### Ordinary-company access terminals

On saved Linux x86 revision `1792877132011:57ded7a6:3`, the `size / 20` loop
in `WorldGenerator::GenerateCompany` `0x0815a770` calls `GenerateComputer(char*)`
`0x0815a610` after the LAN. The overload draws a location, constructs a base
type-0 Computer and sets trace speed 20, action 1 and untargetable. The location
keeps the listed and displayed defaults. `GenerateAccessTerminalName` `0x0813f960`
gives each terminal in the company the same name. `BTree<Computer*>::PutData`
`0x08172aa0` inserts equal names to the left and `VLocation::GetComputer`
`0x0816fd00` continues through equal names until the physical address matches.

The constructor adds one MessageScreen with the owning company as its title
and no next page. `MessageScreen::MessageScreen` `0x08110c60` initializes the
action caption and mail flag to empty. The render entry at `0x080a5400` reveals
the body over 2000 ms and registers controls only for populated actions. Return
at `0x080a5890` is consumed even when there is no next page.

`world.companies` emits the terminals in that order and uses the selected map
and placement helpers. The `access_terminal` host captures the layout and a log
bank. Body 78 keeps the layout and separate addresses. Desktop opens the existing
message-page controller with original English status text. The company-world
check covers sizes 19, 20, 39 and 40, the record check covers layout compatibility,
and the public-service check dials both same-name terminals before and after
fresh-process restore. The mounted retail-data check generated 16 terminals
alongside 120 other ordinary-company computers for its fixed seed.

### Same-name mainframe fallback

Read-only follow-up in `/Users/alex/Uplink.gpr`, `/Linux/uplink.bin.x86`, reused
the Linux x86 binary and SHA-256 above. The analyzed program was idle at saved
revision `1792877132011:57ded7a6:3`.

When the mask-4 pool is empty, `WorldGenerator::GenerateCentralMainframe`
`0x081587f0` uses the same generated name even if the selected company already
has an offline mainframe. `World::CreateComputer` `0x08170b00` inserts the new
computer and copies its name to the new location through `VLocation::SetComputer`
`0x0816fdc0`. `BTree<Computer*>::PutData` `0x08172aa0` goes left on `strcmp <= 0`.
Equality adds another node and keeps the old one. The constructor returns the
newborn pointer. `Generate_RemoveComputer` `0x08132e70` uses its IP for the offer,
completion data and link after the normal constructor draws. There is no extra
target draw or collision retry.

`VLocation::GetComputer` `0x0816fd00` compares the IP of each name match and
continues from its left child on mismatch. The two locations resolve separately,
including for `IsMissionComplete_RemoveComputer` `0x08130790`.
`World::GetComputer` `0x081706a0` stops on the first match through
`BTree<Computer*>::LookupTree` `0x08170220`. The name-index walk at `0x08162840`
emits one key per node, visiting the node, then its left and right subtrees.
`GetRandomComputer` `0x0815a0d0` resolves each through
that first-match lookup before filtering. While the first mainframe is offline,
all occurrences of its name are excluded. When it runs again, every eligible
occurrence contributes an entry pointing to it. The security sweep at
`0x0816cd70` enumerates computer pointers and visits both objects.

A staged replay of the pinned Linux x86 GOG executable ran the type-8
dispatch at `0x0813ee60` up to entry to the offer constructor. It registered
two targetable mainframes with the same name at distinct addresses and supplied
a separate employer. The compiled tree walk, lookup, filter, draw scaling and
fallback factory ran in Ghidra. The fixture supplied the company, new location
and raw random samples. Adapters handled allocation, array storage, C library
calls and the factory's page, file and record storage.

- With both mainframes running, the pool contained two entries. One draw
  selected the second entry, and the offer constructor received the first
  computer. No factory ran.
- With the first mainframe offline, the pool was empty. The selector made no
  target draw, drew the fallback company and called the central-mainframe
  factory once. The offer constructor received the new running, targetable
  mainframe with external access closed. Name insertion kept all three equal
  keys, and the compiled location lookup resolved each address independently.
- After the first mainframe restarted in the same staged world, the pool
  contained three entries. One draw selected the third entry, and the offer
  constructor again received the first computer. No additional factory ran.

The replay stops before retail offer publication. Standalone publication,
admission and save reopening were checked with
`ctest --test-dir build/release -R '^remove-computer-generation-contract$' --output-on-failure`
on macOS.

Standalone saves use address identity and accept repeated raw names on type-4
computers of the same company. For masks 4 and 0x46, the default
`missions.generate` inserts the saved computers into the name tree in creation
order, walks the tree in preorder and resolves each key to the first matching
computer. The kind-8 dispatch at `0x0813ee60` passes mask 4. The ALL branches
of `0x0813ed20` and `0x0813dad0` pass mask 0x46. Lua owns selection and the
selected `world.central-mainframe` creates each birth. C++
validates and publishes the distinct addresses, computer facts, offer, RNG and
successor together. The saved format and catalog IDs are shared with ordinary
mainframe births. [Generation contract](../content/missions.md#remove-computer-generation).

The [scheduled generation contract](../../tests/remove_computer_generation.py)
covers the same-name birth, stale-candidate rollback, route to the newborn,
automatic/Contact admission and fresh-process reopening under a provider that
fails on activation. Independent vectors check another birth while the first
match is offline and the first match's repeated entries with both machines
running. A distinct-name vector places the two mainframes on opposite sides of
the tree root, so the draw selects a different machine in preorder than it
would in creation order. The captured ALL-file journeys also compare the
selected target address. Their fixture uses a no-op background activity rule
to hold the RNG input fixed at the scheduled mission draw. These checks use
synthetic worlds on macOS.

### Console state, deletion and presentation

The console's +0x44 flag belongs to the interface, not the saved Computer. SYS
finalization sets it to one; constructing another console starts it at zero.
With a missing kernel, SHUTDOWN changes running state immediately except on a
LanComputer, then queues failure text and a later disconnect. The intact-kernel
branch queues reboot text without writing running state. SHUTDOWN checks Proxy
before choosing either branch.

DELETEALL first builds its display/work queue; mutation occurs when its named
callback runs. SYS schedules boot/kernel/os messages and a SYS callback using
0/5000/5000/5000 millisecond delays in execution order. If the bank has no data
files at request time it also queues USR finalization after SYS. USR queues file
messages below the populated-count bound in reverse index order with
size-times-150 delays, then its completion
text and Format callback. LOG uses reverse visible-slot order and 300 millisecond
message delays before replacing the visible entries. Neither SYS nor LOG checks
Firewall. Named callbacks do not repeat the initial Proxy/Firewall checks.
PUB and REC report inaccessible; an invalid directory selects root. The branch
string bytes at 0x0819be39/0x081b0a9a/0x0818ddc0/0x0819bc14/0x0819c50b confirm
SYS/LOG/USR/PUB/REC respectively.

At 0x08092f67..0x08092f83 the dispatcher selects x87 truncation toward zero,
converts the UI-clock value to signed 32 bits, restores the control word and
adds the command delay for the deadline. It zeroes that delay before reinserting
the command. Update respects the paused flag, uses -1 for no wait and checks a
strict deadline comparison. These are presentation timings owned by C++; game
permissions and outcomes remain Lua work. The input path has no command-history
operation. Pending commands own copied text; destroying the interface drops the
queue. The standalone view must also retire its field input and caption work.

Create positions the title at 20/30 with size 405/15, border at 20/45 with size
405/325, and 21 rows at x=22, y=50+15*i with size 390/15. The input is
20/371 with size 355/15, and Post is 375/371 with size 50/15. Prompt text is
current-directory followed by colon and greater-than. The native misspellings
Direcory listing of SYS: and Not accessable from console. are display text.
USR's empty check uses DataBank::GetDataSize, while SYS's extra format check uses
NumDataFiles; a sparse USR extent containing only holes does not print No files
found. Directory rows appear in reverse index order because of front insertion.

An intact reboot queues Shutting down system, System shut down complete,
Rebooting, Loading Kernel, Loading Operating System, Starting User Services,
Running Console Services and Reboot completed with delays
500/500/2000/4000/2000/2000/2000/2000 milliseconds. A failed boot shares the first
four, then queues Failed after 5000 milliseconds, the disconnect warning after
2000 and DISCONNECT after 3000. Each caption reveal adds its own pause. The
Proxy refusal for shutdown is a modal Error, while deletion prints a queued line.
The default game-policy provider maps these permissions and mutations through
[console operations](../content/security.md#selected-console-operations). The
[ConsolePage](../../src/app/console_page.cpp) applies those findings to ordinary
company and initialized TestMachine views. Synthetic command/pixel checks are
separate from retail interactive parity.

The ComputerDestroyed assembly at 0x08141492..0x08141531 resolves the decompiler's
argumentless str() calls: fetch response, impact, method and introduction streams,
then join introduction, method, impact and response with two newlines between
each section. The data-destroyed/salvaged sentence is already appended to the
method stream with one leading newline. The headline is the separate first draw;
no additional RNG is consumed during assembly.

The completion predicate does not test the current running flag, file count,
news date, message body or a claim-specific news timestamp. It does not skip an
earlier matching partial entry to search for a later full one. Type 6 increments
Player's systems-destroyed counter at +0x354 only when the incoming message's
From is PLAYER, before common completion. Message::SetFrom at 0x081630f0 writes
Message+0x90; SetTo at 0x081631b0 writes Message+0x10. Type 5 does not increment
that counter;
it sends Problems with mission completion, divides the remaining payment by two
with native signed integer semantics, and then uses common completion. Target
lookup failure is a native assertion, not a successful destruction result.

Generation advertises destruction of data and shutdown, names the target and
address, sets an employer contact of internal@<company>.net, gives the target
link and offers no generated login code. Payment uses a normal draw with a mean
of difficulty * 1600 and a spread derived from nominal * 0.3. Its converted integer
result is divided by 100 and multiplied by 100 using signed integer operations;
the maximum derives from payment * 1.1. The
[assembly mapping](#remove-computer-offer-arithmetic-and-target-birth) resolves
floating-point stores and x87 integer conversion/control-word behavior.
Backdate draws occur before the running-game decision
on whether to retain the generated date, as in other ordinary factories.

These are mixed responsibilities under the standalone ownership contract. Lua
chooses generation, news, completion, partial payment and gameplay effects. C++
validates canonical identities and atomic publication when an operation touches
several owners, including running state, file/log banks, news, ratings or assignment
removal. C++ owns console editing/navigation and its queued display messages.
[The selected completion query](../content/missions.md#remove-computer-completion-query)
now maps ordered raw news metadata to missions.remove-computer.
[Deferred mail](../content/mail.md#remove-computer-completion-mail) maps partial
settlement, full-only tracking, +30 moral changes and common rewards to
world.mail v15 and its checked C++ publisher. The new APIs are standalone
contracts; native code has no corresponding content-pack API.

The existing [stored kind-8/NPC attempt](npc-trace-publication.md#npc-shutdown-attempts)
is a prerequisite. Captured Player assignments now support deferred claims;
generation and admission now use the selected v19 path; captured mask-4 Player target navigation is implemented below. Current
[security reset](../content/security.md#selected-offline-recovery) now admits the
known-clean offline branch through the selected computer-destruction-news child.
The default retains the five draws, captured flag, type 5/6, target/date and
paragraph contract. C++ publishes the report, running flag, clean zero and
delete-flag acknowledgement atomically without touching logs, credentials or
disabled systems. Replacements can change report text/kind/RNG or request silent
clean recovery. The independent fixture comes from the native stream branches;
query and live checks retain exact text, custom outcomes, failure rollback and
fresh offline/online phases. NPC default/custom recurring checks now earn the
offline target, preserve two saved reset boundaries and reopen UserID.

<a id="offline-destruction-reports-after-reopening"></a>
In Linux x86 Ghidra revision `1792877132011:0c9fe5fc:3`,
`NewsGenerator::ComputerDestroyed` at `0x081412b0` passes a null second
field to `News::SetData` at `0x08106620` for both report types. The setter
stores one space for that field.

A windowed macOS 1.6.9 probe reopened two staged copies of the seed-123456
save. The same offline mainframe had files, a disabled device and a paired
suspicious log in both copies. The saved deletion flag was clear in one
copy and set in the other. The direct check at `0x1000d9f20` consumed five
bound-3 draws in each case. It prepended a type-5 report for the clear flag
and a type-6 report for the set flag. Both reports carried the sweep date,
the mainframe address and one space in the second field.

Recovery brought the mainframe online and cleared the deletion flag.
Files, paired logs, records and the disabled device were intact. Reopening
again retained the report and the recovered state. This check staged the
offline state and called the computer callback directly.

On Linux revision `1792877132011:57ded7a6:3`, the positive offline path
in `Computer::CheckForSecurityBreaches` `0x0810aec0` skips the destruction
report, restores running state, calls `Computer::DisinfectRevelation`
`0x08109d90` and clears the deletion byte at `+0x114`. Disinfection passes
the computer address at `+0x94` to `PlotGenerator::Disinfected` `0x0814e8a0`
before zeroing the computer's version at `+0xb8`. The plot owner removes
matching entries before testing whether its list is empty. `PlotGenerator::Save`
`0x08144340` and `PlotGenerator::Load` `0x081446f0` serialize that list at
`+0x258` independently of the computer versions.

The [standalone recovery contract](../content/security.md#selected-offline-recovery)
uses unique tracked addresses and calls the selected rule with the remaining
count. A synthetic two-computer sweep checks callback order, RNG, rollback
and saved continuation. `Computer::Update` `0x08109de0` gates its
running infection branch on a version above 1.0 and a world date strictly
after the infection date plus three minutes. `Computer::Save` `0x0810a340`
and `Computer::Load` `0x0810a570` serialize that date at `+0xbc`. Standalone
Body 101 captures the date when a scene starts a new infection. The
[running sweep](../content/world.md#computer-activity) covers local shutdown,
bank clearing, selected plot notification and disconnect. The sweep resumes
ordinary log activity after those effects.

On Linux revision `1792877132011:57ded7a6:8`, timed shutdown calls
`DataBank::Format` `0x08112ca0` after clearing the running flag. Format sets
`DataBank+0x24`, the pending deletion byte at `Computer+0x114`. The timed
shutdown leaves it set. The later infected-offline branch of
`Computer::CheckForSecurityBreaches` `0x0810aec0` clears it after disinfection.

##### Destruction claims after infected recovery

The Linux kind-8 checker at `0x08130790` looks for type-5 or type-6
news carrying the target address. The offline branch at `0x0810aec0`
publishes destruction news only when the pre-restart infection version
is zero. `World::Update` at `0x081702f0` advances the recipient tree
before the scheduler. Ghidra revision `1792877132011:0c9fe5fc:3`.

A windowed macOS 1.6.9 replay staged the same type-8 assignment and
offline mainframe with a pending deletion flag in two copies of the
seed-123456 opening save. One copy also tracked a Revelation 2.0
infection. Each save had a queued claim and a due security check. The
debugger set the clock and called `World::Update` at `0x10014be20`
after reopening. Both first claims received a reply and left their
assignments active. The security check ran afterward and renewed its
deadline. Both targets restarted with the deletion flag clear. Clean
recovery published one type-6 story. Infected recovery cleared the
tracked infection, kept its date and published no destruction story.

The probe reopened both recovered saves and submitted a fresh claim.
The clean case paid 15,000 credits, applied +7 Uplink and +30
Neuromancer and retired the assignment. The infected case kept the
assignment, balance and scores. Another reopen retained both outcomes.
Ghidra revision `1792887617858:aebc3458:3`.

The synthetic `remove-computer-mail-contract` verifies the initial
retry, the recurring deadline, the report and its five RNG draws in the
clean case, and the absence of report draws in the infected case.
The next claim checks the destruction counter, award and retained
assignment. Fresh-process runs reproduce both ticks from the saved
pending claim.

<a id="infection-dates-after-recovery"></a>
Both the offline sweep and `PlotGenerator::RunFaith` `0x0814e030` call
`Computer::DisinfectRevelation` `0x08109d90`. It notifies the plot for a
positive version, then clears the version at `+0xb8`. The date at
`+0xbc` stays in the computer and its save record. The next infection
writes the current world date through `0x08109d00`. Rechecked in Linux
revision `1792877132011:57ded7a6:28`. macOS 1.6.9 follows the same
sequence through the offline branch `0x1000d9f20` or Faith
`0x100125e00` and disinfection `0x1000d9aa0`. Its version and date
are at `+0xc8` and `+0xd0`, saved and loaded through `0x1000dabc0`
and `0x1000daa80`. Ghidra revision `1792887617858:2b0e7620:81`.

A windowed macOS probe reopened a private CounterAttack checkpoint.
It invoked the Revelation launch and Faith callbacks on a running target
and checked that cleanup removed the address from the tracked list and
retained the original date across save and load. It advanced the clock by
one minute and reinfected the same computer. The new infection stopped
the computer and replaced the date. The offline sweep restarted it,
zeroed the version and kept the new date through a second save and load.
The debugger supplied the launches and clock advance.

The running branch draws computer masks 2 and 6 before it calls either
transmission. `GetRandomComputer` `0x0815a0d0` keeps ordered name occurrences
and filters by the running, targetable, type and company facts. Both masks
choose Internal Services in `GenerateComputer` `0x0815a050` when an empty pool
requires a birth. Both attempts call `RunRevelation` `0x0814e470`, the
same wrapper used by Console. In revision `1792877132011:57ded7a6:28`
it calls `Security::NumRunningSystems` `0x0811e420`, which counts enabled
systems whose bypass flag is clear, and checks the Player trace before
calling `0x0814d5d0`. A reached trace resists either transfer. An active
trace resists a target with every system running. Successful high-version
transfers set the version and current date
in `InfectWithRevelation` `0x08109d00` and append the target address in
`PlotGenerator::Infected` `0x081451b0`. The selected transmission rule covers
that spread and fallback creation. The campaign startup check runs the
timed sweep during an active trace. With the firewall bypass paused, the
selected target resists both attempts. With it active, the first attempt
infects the target and the source shuts down with its files marked for
deletion. Reopening the save preserves the infection and clears the bypass.

<a id="campaign-infection-attempts"></a>
`PlotGenerator` constructors `0x081515d0` and `0x08151790` initialize the
four-byte attempt counter at `+0x24c` to zero. `RunRevelation` `0x0814e470`
increments it for a clean target before calling `0x0814d5d0`, including when
trace resistance blocks the infection. Positive targets skip the increment.
`PlotGenerator::Save` `0x08144340` writes the counter and `Load` `0x081446f0`
reads it. Body 102 captures known totals. `Infected` calls
`Revelation_ReleaseUncontrolled` `0x081450b0` after each append that leaves
more than 19 entries. The [selected outbreak rule](#grand-tour-victory)
receives the count after append and queues the base victory response.

<a id="scene-infection-launch"></a>
The direct `PlotGenerator::RunRevelation` overload at `0x0814d5d0` accepts an
exposure argument from its caller. A clean computer with positive exposure
enters `Computer::InfectWithRevelation` `0x08109d00` before the address is
appended by `Infected` `0x081451b0`. The computer records version and world date.
For a version at or below 1.0 it also clears the running flag, formats the
file bank, and empties the log bank before the append. The direct overload
skips an already positive version. It does not inspect the Player's trace or
disconnect the Player. The low-version `Run_Act2Scene2` call at `0x0814ded0`
increments the attempt total before invoking the overload. Direct calls from
`Run_Act5Scene2` `0x0814d700` and `Run_Act5Scene5` `0x0814e160` omit that
increment. Reads retain Linux revision `1792877132011:57ded7a6:3`.

<a id="arunmor-launch-with-missing-world-entries"></a>

A read-only replay (`replay-7kuxupk4`) of the pinned Linux x86 game entered
Act 2 scene 2 through `RunPlotSceneEvent::Run` at `0x0816dc00`. The harness supplied
synthetic computer and location trees. The compiled lookups ran against
three incomplete worlds, starting at three attempts and Faith 1.0.

| World entry | Retail cutoff |
| --- | --- |
| Missing Arunmor computer name | `World::GetComputer` at `0x081706a0` returned null. At `0x0814df27` the scene incremented the counter and the next address lookup passed an invalid key to the comparison routine. |
| Computer present, address absent | `RunRevelation` reached the missing-location assertion at `0x0814d6bb`. |
| Address present, computer binding absent | `VLocation::GetComputer` at `0x0816fd00` returned null. `RunRevelation` reached the missing-computer assertion at `0x0814d6eb`. |

All three stopped at the failure boundary with four attempts, phase 2.2
and Faith 1.0, before any infection, bulletin, random draw or successor.
The replay stopped before the invalid memory access or assertion write.
It captured no retail save outcome for these cases. A control with stored
faction 2 returned before the lookup and retained three attempts.

The standalone scene counts the attempt before handling the missing-name
result. The compatibility notice commits with phase 2.2 and the incremented
counter. Faith, news and RNG stay as they were. The campaign startup
fixture checks the branch and round-trips the changed count.

A separate standalone replay copied the [registered inquiry checkpoint](session-start-date.md#independent-linux-arunmor-launch-at-seed-123456)
and renamed the single matching computer. It dispatched just the saved
Act 2 scene one second after its deadline and kept the other ten events
in order. The result recorded phase 2.2, one attempt, Faith 0.0, the
existing thirteen news items and one additional compatibility message.
The selected rule left the RNG state, infection list and queue sequence
intact. A fresh process reopened the output save with the same result.
With the name restored, a separately dispatched Act 2 scene then recorded
attempt two, published the second-attempt headline and queued Act 3 scene 1.
The infection and deadline survived another reopen.

Act 5 scene 2 interleaves three `WorldGenerator::GetRandomComputer(6)`
calls with three direct launches. Scene 5 makes one such draw and launch.
`GetRandomComputer` at `0x0815a0d0` uses the same name-index traversal
as timed spread, including repeated occurrences of a name. The pool requires
a running, targetable computer outside Government and matching the mask.
Already infected computers remain eligible. The native caller does not
redraw when the launch skips an already infected computer. If the pool
is empty, `GenerateComputer` at `0x0815a050` creates Internal Services for
the selected company because mask 6 includes bit 2.

<a id="scaled-revelation-target-draws"></a>
Linux x86 revision `1792877132011:0c9fe5fc:4` calls
`NumberGenerator::RandomNumber(int)` at `0x08143e80` with the filtered
computer count. Fallback `GetRandomCompany` at `0x08154c80` calls the same
function with the full company index count for each draw. The Linux index
converters at `0x08162840` and `0x08162910` visit the current entry before
the left and right subtrees. The bundled `world.plot-transmission` rule
scales 31-bit portable draws at both selections.

A windowed macOS 1.6.9 probe, Ghidra revision `1792887617858:aebc3458:3`,
left two eligible computers in the native selector's name order.
It dispatched Act 5 scene 5 through the debugger. Seed 1 supplied
16807, which selected the first site. Repeating seed 1 kept its positive
infection and left the second site clean. Seed 65000 supplied 1092455000,
which selected the second site. The two raw draws have opposite parity
from their scaled pool positions. The macOS selector at `0x10013a140`
uses the name order from the in-order converter `0x10013b110` and calls
`0x10011ac10` with the eligible count. Its company fallback at
`0x10012f130` uses the same scaler on the company index.

The startup check pins a scaled mask-6 draw and the destinations of two
shutdowns in one sweep. The offline recovery check stages two fallback
companies and verifies the rejected draw, the chosen company's computer
and the next singleton selection after the birth.

The [selected scene hosts](../content/sessions.md#campaign-scene-infection-launches)
separate the counting decision from the checked application of an infection.
Scenes can draw a target through the same selected provider as spread and
supply the version and timing to the launch. The offline-recovery suite checks
both timing paths, a repeated draw, an empty-pool birth and scene rollback.

<a id="console-program-entry"></a>
`ConsoleScreenInterface::RunCommand_RUN` `0x08090990` scans file slots to the
sparse extent on both phases. The first checks USR and executable type 2
before queuing two captions and the 1,000 ms continuation. The continuation
resolves the first case-folded filename again and dispatches by name. On the
Revelation branch it reads the file version at `+0x54` and calls `RunRevelation`
`0x0814e470` with the computer address. Standalone rechecks type 2 at dispatch
and uses original launch captions. The selected program rule gets the live
file and trace facts on this checked world candidate.

For a clean target, `RunRevelation` `0x0814e470` computes exposure 1 when
all systems run, 2 when some run and 3 when none run and at least one exists.
`Security::NumRunningSystems` `0x0811e420` counts slots with enabled byte
`+0x0c` set and bypass byte `+0x0d` clear in Linux revision
`1792877132011:57ded7a6:28`. An active trace subtracts one. A completed
trace sets it to zero. The wrapper
increments `+0x24c` before calling `0x0814d5d0`. Positive exposure calls
`Computer::InfectWithRevelation` `0x08109d00` and then records the address in
`Infected`. At version 1.0 or below, the computer mutation stops the host,
formats the file bank and empties logs before the address is recorded.
`NewsRevelationUsed` `0x08145370` supplies type 6, target address and empty
second metadata for the low-version attempt even when resisted. It chooses the
headline group using the signed attempt counter and the details using exposure.
Counts 0 and 1 choose the first headline. Count 2 chooses the second.
Both append the target's company name. Every other count uses a general
headline without a company name. Linux revision `1792877132011:57ded7a6:28`
reports containment at exposure 0. Exposure 1 reports file and log loss on
the target alone.
Exposure 2 reports damage to the target and nearby systems. Exposure 3
reports damage across the company network. Act 2 scene 2 and Act 5 scenes 2
and 5 pass exposure 2 to the same direct overload. The bundled Console and
scene rules share the report arguments, including the affected company in
the first two headline groups. The startup check covers both company
headlines, a save with unknown attempt history and reopening a new report.
The console check reopens a plain headline from an earlier provider.
The Linux wrapper disconnects only if the location resolved by the
Console's primary computer address is the same object as
`Person::GetRemoteHost` `0x08164380` returns. The macOS Console at
`0x10004f130` also passes the primary address. Its wrapper at
`0x100125b70` uses the same location identity check. A modem location
resolves to the same physical computer for launch effects and has a separate
location identity for the disconnect check. Ghidra revisions
`1792877132011:57ded7a6:28` and `1792887617858:2b0e7620:3`.

The default launch rule uses those outcomes and original catalog text.
Console supplies the live security description to the rule. The Maiden Flight
check reaches the launch with an active trace and a bypassed firewall. The
checked console candidate stages the report and infection before using the
shared disconnect publisher for a direct route. Desktop preflights the
destination screen. After reopening a saved LAN, the synthetic modem journey
dials its modem, authenticates at the main server and runs a low-version
executable from Console. The physical computer stops and gets its report,
and the modem route and Console stay active without a disconnect log.
The default offline recovery clears a tracked infection on the later sweep.

#### Console programs after an NPC shutdown

Linux x86 `Agent::AttemptMission_RemoveComputer` (`0x080fffd0`) calls
`Computer::SetIsRunning(false)` (`0x08109a50`). The write changes the
running byte only. The NPC attempt leaves the Player's route, Console
screen and file bank in place.

`ConsoleScreenInterface::Update` (`0x08093100`) dispatches the delayed
command when the timer expires. The RUN continuation (`0x08090990`)
resolves the executable again and calls the selected program routine.
`RunFaith` (`0x0814e030`) checks the infection version and may call
`DisinfectRevelation` (`0x08109d90`). `RunRevelationTracer` (`0x08146340`) writes the target's
primary address, after which Console searches for the program to remove it.
The Revelation wrapper (`0x0814e470`) checks the target's version, trace
and security systems. These paths have no running-flag check. The primary
address comparison still governs disconnection. Confirmed in Ghidra
revision `1792877132011:0c9fe5fc:3`. The macOS RUN continuation
(`0x10004f130`) calls the corresponding routines at `0x100125e00`,
`0x100126ad0` and `0x100125b70` in revision `1792887617858:aebc3458:3`.

`lan-modem-contract` reopens a synthetic LAN, authenticates at its main
server through a modem, and dispatches a scheduled NPC shutdown while
Console is open. Faith cleans the infection and retains its date without
restarting the computer. Tracer records the primary address and removes its
copy. A fresh Revelation launch infects the stopped computer and leaves
the modem route connected. The native comparison is static.

<a id="retail-revelation-on-stock-modem"></a>
On windowed macOS retail, revision `1792887617858:2b0e7620:3`, a debugger
check reopened a copy of the same registration save for each case. Native
location lookup `0x10014b210` returned distinct objects for the primary
address and a generated kind-9 modem. Both resolved to the same running LAN
computer through `0x100149580`. Native dial dispatch `0x10003d1a0` stored
the dialed address and entered LAN access for the primary or modem access
for the alias.

The debugger invoked the Console's launch wrapper `0x100125b70` with the
target's primary address, disconnect enabled and Revelation 0.5. In both
cases the wrapper stopped the computer and formatted its file bank. The
primary route disconnected and left one log entry. The alias retained its
route and modem access page and left the log bank empty. The same results
held after ten frame updates.

Two more runs seeded Revelation 1.25 through `0x100125d50` and set the world
clock before calling `Computer::Update` at `0x1000dadf0`. Both routes stayed
connected at 180 seconds. At 181 seconds the computer stopped and formatted
its file bank on both routes. The primary route disconnected and left one
log entry. The alias kept its route and modem access page and left the log
bank empty, including after ten frame updates. The debugger drove the
launch and update calls. This check establishes the native effects and
route handling at those calls. The standalone Console check above covers
the command entry and the authenticated LAN flow.

`PlotGenerator::RunFaith` `0x0814e030` reads the computer's version at `+0xb8`.
A nonzero version at or below the file's version jumps directly to
`Computer::DisinfectRevelation` `0x08109d90`. The other branch subtracts the
file version, multiplies by binary32 `-0.5`, adds binary64 `1.0` and scales by
binary32 `100.0`. Instructions at `0x0814e098` through `0x0814e0bf` select
truncation toward zero for `FISTP`. The call to `RandomNumber(100)` succeeds
on an inclusive comparison after clamping the cutoff to at least 33. This
branch also draws for a clean computer. The disinfection call runs the plot
notification before clearing the positive version.

Linux `NumberGenerator::RandomNumber(int)` at `0x08143e80` converts the
31-bit `rand()` result with a binary32 constant of 2⁻³¹, multiplies by
the bound, and truncates toward zero in x87. `RunFaith` calls it with 100
at `0x0814e0cc`. Act 5 scene 5 calls it with the raw tracked list length.
The bundled program and scene apply that range calculation to the portable
session stream. Linux x86 revision `1792877132011:0c9fe5fc:4`.

<a id="remote-faith-results"></a>
The Linux x86 continuation in `ConsoleScreenInterface::RunCommand_RUN`
at `0x08090990` reads the target's version at `+0xb8` after
`RunFaith` returns. At zero or below it queues a success line followed
by a purge line. A positive version produces a failure line and a line
reporting that Revelation remains active. Both lines carry zero delay.
The macOS 1.6.9 continuation at `0x10004f130` does the same after the
call at `0x100125e00`, reading the target's version at `+0xc8`.
This also reports success for a target that was already clean.
Ghidra revisions `1792877132011:57ded7a6:28` and `1792887617858:2b0e7620:3`.

The default `world.plot-program` rule runs that decision. The host removes
the tracked address and passes the prior version and the remaining count to
an opted-in `plot-recovery-v3` through `plot-recovery-v6` provider, then clears the local version and
keeps the saved infection date. The console uses authored English result lines under
`remote.console.faith.*`. An unknown version in a standalone save leaves
the result unreported. The console check exercises the two visible
results at the inclusive RNG threshold and its next value, a clean
target, unknown history, a changed callback, a late callback failure,
and save/reopen. The
[base CounterAttack callback](#campaign-recovery-reward) sends its notice
and settles the objective on eligible cleanup.

<a id="queued-faith-on-a-security-sweep-tick"></a>

Linux `Game::Update` (`0x0805ab80`) updates the world before the interface.
The type-3 notification (`0x0816cd70`) runs the computer security sweep
from the world scheduler. Its stopped-computer branch
(`0x0810aec0`) restarts the host and disinfects it. It produces a destruction
report only if the version was zero before the restart.
`PlotGenerator::Disinfected` (`0x0814e8a0`) can queue the containment
report for three hours later. The later `Interface::Update` (`0x08062ef0`)
dispatches the remote Console's `Update` (`0x08093100`). A due RUN
continuation then sees the clean computer. `RunFaith` (`0x0814e030`) makes its clean-target draw, and
Console reports success. These paths were read at Ghidra revision
`1792877132011:0c9fe5fc:3`.

Windowed macOS 1.6.9 replay `route-p7kxjjw6` started from the saved
[armed raid](#arunmor-winning-code-after-native-reload). The probe kept one
tracked computer offline at version 0.5 and moved the inherited events
one game day away. It saved a new type-3 sweep at the current game date.
After opening that profile in a fresh process, the probe copied the issued
Faith to the target, staged the Console connection and queued the original
RUN continuation with its live one-second delay.

At world deadline equality, the original game update at `0x1000116d0`
left the sweep and the waiting Console command pending. On the next
admitted world update, three game seconds after the deadline, the type-3
callback at `0x100143de0` ran the offline restart. The trace recorded
Faith's one draw at `0x100125e96` after the computer was running,
its version and the tracked list were clear, and objective 4 was complete.
Console reported a successful purge and kept the connection open. The
computer retained its infection date and the Uplink news count stayed
at ten. The source addresses refer to `/macOS/Uplink`, Ghidra revision
`1792887617858:aebc3458:3`.

Another process reopened the recovery notice, 53,000-credit balance and
winning code. The sweep's successor stayed eight hours after its original
deadline. The single containment report stayed three hours after the
admitted update.

`console-page-contract` arms CounterAttack recovery on a stopped,
infected host and submits Faith through Desktop. At equality, the
world event and command both wait. On the next admitted update with
both due, recovery restarts the host, clears the tracked infection and
queues one containment report. Faith leaves the connection open,
reports a clean target and consumes one draw after the sweep. The
case checks the absence of destruction news and the saved report
deadline. It uses a synthetic session and static native evidence.

`RunRevelationTracer` `0x08146340` copies the computer address into the 24-byte
slot at `PlotGenerator+0x232`. The zero write at `+0x249` terminates that slot.
The constructors initialize it to the sentinel `None`. `Save` `0x08144340`
and `Load` `0x081446f0` serialize the address. `IsMissionComplete_Tracer`
`0x08150110` resolves the expected computer and compares its address with
the slot. Its caller is the campaign reply handler `0x08151950`.

After the address write, the Linux x86 console continuation at
`0x08090990` prepends four status lines. The concealment line has a
1,000 ms delay, followed by completion, visibility and listener lines
with zero delay. It then scans physical file indices below
`DataBank::NumDataFiles` `0x081119d0`, which counts occupied entries.
The first exact, case-sensitive `RevelationTracer` match is passed to
`DataBank::RemoveDataFile` `0x08112940`. Removal clears the file's memory
cells and sets the deletion flag if the bank is now empty. Entries past
the occupied-count limit can survive. The captions and saved address
precede the scan and apply even when no entry is removed. The macOS
continuation at `0x10004f130` records the address through `0x100126ad0`,
queues the same sequence and scans to the occupied count from
`0x1000dfe40` before removal at `0x1000e07d0`. Ghidra revisions
`1792877132011:57ded7a6:28` and `1792887617858:2b0e7620:3`.

A windowed macOS probe opened the generated ARC Internal Services
computer's Console page 8 and invoked the RUN continuation at
`0x10004f130`. With the only copy in slot 1 and a hole in slot 0, the
handler saved the ARC address, left the file in place and kept the pending
deletion flag clear. With the only copy in slot 0, it saved the address,
removed the file, freed its memory slots and set the flag. Native reload
retained both the address and pending deletion. The debugger staged file
placement and entered the continuation directly.

The default rule uses `install_tracer` to record the address and request
concealment. The console presents that outcome with authored English captions
from `remote.console.tracer.*`. The focused console check exercises a dense
bank, a skipped sparse slot, the last file's deletion flag across reopening,
a replacement using the old address-only host and a replacement failure
after staging installation.
Body 103 captures the address for the [Act 4 claim](#tracer-outcomes).
[Console program contract](../content/security.md#tracer-installation)

<a id="campaign-program-delivery"></a>
In Linux revision `1792877132011:57ded7a6:15`, `GenerateMission_Tracer`
`0x08148b50` calls `GenerateEmptyFileServer` `0x081572e0` for Arunmor before
placing `RevelationTracer` with `Data::SetDetails(2, 3, 0, 0, 1.0, 0)`.
Four `RandomNumber(26)` draws supply the reversed four-letter suffix on
`temp`, with `tracer` and security 3 in the account record. After that write
the factory looks up ARC Internal Services by name. A missing target leaves
the source site, program and account in place and the factory and caller
each publish a compatibility notice. Success gives objective 1 difficulty
10, payment fields 10,000 and 11,000, minimum rank 10 and acceptance rank 99.
`Mission::GiveLink` `0x08105220` appends ARC first and the File Server second.
The only code belongs to the File Server.

`Run_Act4Scene1` `0x0814aee0` calls `Agent::GiveMission` `0x08101cf0` for
faction +1, which grants the mission's links and code. Other factions use
`CompanyUplink::CreateMission` `0x08103920` and queue `(4, 13)` after seven
days plus `RandomNumber(2)` hours. Both then queue `(4, 7)` after four days
plus `RandomNumber(5)` hours. The [shipped scene](../content/sessions.md#tracer-assignment)
uses selected File Server generation, existing assignment grants and board
Contact. Startup checks the partial setup for a missing target, both delivery
paths, the four letter draws, both deadlines, and access and reopening after
Contact acceptance. The console fixture issues different terms and an offer
from a replacement scene.

#### Campaign delivery account name collisions

The Linux Tracer (`0x08148b50`), Leader (`0x08148520`), Infiltration
(`0x08147ce0`), Darwin (`0x08147130`), CounterAttack (`0x08147850`) and
Directory (`0x0805df90`) factories all write Name, Password and Security
before calling `RecordBank::AddRecord` (`0x0811c480`). It appends the record
without a name or password lookup. `GenerateEmptyFileServer` (`0x081572e0`)
uses a UserID page. Its Proceed handler (`0x080b75b0`) calls the joint
Name/Password query at `0x0811d7c0`. `GetRecord` (`0x0811d590`) returns the
first matching record, which supplies Security. Revision
`1792877132011:57ded7a6:28`.

The player's code bank has a separate rule. `Agent::GiveCode` (`0x08101540`)
ignores an exact duplicate and replaces the earlier code when the address
and parsed name match. Both assignments keep their own code. A remembered
password replacement does not remove the older server account.

The windowed macOS 1.6.9 [paired CounterAttack probe](#paired-arunmor-launches)
also ran with the same C RNG seed before each launch. The two briefings
contained the same generated name and password. The File Server appended
two account rows. Both account rows, both assignments and the deadline pairs
survived reopening.

The bundled `world.plot-scene` uses `append_delivery_account` through the
existing `repeatable-program-delivery-v1` feature. Standalone preserves the
ordered File Server records with the existing save fields. The campaign
check exercises an exact collision through reopen. The replacement scene
checks one name with two passwords and the remembered-code replacement.
The authentication check confirms both passwords and first-match security.

#### Campaign delivery selection draws

All six issuers in the four pinned builds make four bound-26 draws
before creating the File Server account. Linux x86, Linux x86-64 and
Windows x86 format the suffix in reverse draw order. Windows pushes a
character after each draw. Linux x86-64 sends the fourth, third and
second draws in the first three variadic argument registers and the
first draw on the stack. macOS places the letters in draw order.

| Issuer | Linux x86 first letter draw | Linux x86-64 first letter draw | Windows x86 first letter draw | macOS first letter draw | macOS formatter call |
| --- | --- | --- | --- | --- | --- |
| Tracer | `0x08148c2c` | `0x004e3a41` | `0x0049fab8` | `0x100126ba5` | `0x100126bf4` |
| Leader | `0x0814866a` | `0x004e3589` | `0x004a00f6` | `0x1001273ff` | `0x10012744e` |
| Infiltration | `0x08147dad` | `0x004e2e2e` | `0x004a06cb` | `0x100127c4a` | `0x100127c99` |
| Darwin | `0x081471e2` | `0x004e2440` | `0x004a14c6` | `0x1001285f8` | `0x100128647` |
| CounterAttack | `0x081479b5` | `0x004e2a90` | `0x004a0ee4` | `0x100129945` | `0x100129994` |
| Agent Directory | `0x0805e120` | `0x00416389` | `0x004b3e0b` | `0x10001677c` | `0x1000167ce` |

Directory selects a company, opens or creates its File Server and draws
the password before requesting the four letters. The Windows calls at
`0x004b3d64`, `0x004b3dd4` and `0x004b3e02` match the order of the
named Linux x86-64 calls at `0x004162ed`, `0x00416363` and `0x00416374`.
The company selector is called at `0x0805e074` on Linux x86 and
`0x10001671e` on macOS. Windows script 71 reaches the issuer at
`0x004b3c40` through the jump at `0x004b4c3d`.
All six Windows issuers write Name, Password and Security and append
the record through `0x004a9260`. These Windows and Linux x86-64
comparisons use static disassembly.

With bounded results 0, 3, 6 and 13, the three reverse-order builds
produce suffix indices 13, 6, 3 and 0. A host replay of the bundled
`world.plot-scene` callback matches that order for all six issuers.
It verifies that the same server and login reach the account and
assignment, including the Directory company and password draws,
CounterAttack formatting and the Infiltration and Darwin deposits.
Separate issuance probes cover live account creation and save behavior.

#### Offline campaign File Servers

The Linux factory `0x081572e0` and macOS factory `0x100139b70` return the
result of the named computer lookup when it exists. Only a missing name
enters allocation. The Linux callers for Tracer (`0x08148b50`), Darwin
(`0x08147130`) and the Agent Directory (`0x0805df90`) use the returned
server without testing its running flag. The macOS callers at
`0x100126b10`, `0x100128580` and `0x100016450` do the same. Ghidra
revisions `1792877132011:57ded7a6:28` and `1792887617858:2b0e7620:3`.

A windowed macOS 1.6.9 probe opened a copy of the Act 3 checkpoint,
prepared an empty Arunmor File Server through the native factory and
advanced the clock to the saved scene deadlines. The debugger stopped the
server at entry to Act 4 scene 1. The Tracer factory reused that server,
placed the program and wrote the account. The scene published the board
offer with the existing server's link and code and queued both successors.
Reload retained the stopped flag, file, account, offer and deadlines.
Standalone exercises offline reuse for both board and direct Tracer
delivery and for a replacement scene.

#### macOS Tracer on a full File Server

A windowed macOS 1.6.9 probe loaded the
[Act 3 checkpoint](#macos-arunmor-incident-and-services-update) and
filled a test Arunmor File Server's 100-unit bank using the native file
placement routine. The debugger advanced to one second after each scene
deadline. Act 3 scene 3 published the unaligned findings, and scene 4
included the saved lead's real name. Each used one hour draw for its
successor.

The Tracer factory at `0x100126b10` reused the File Server.
`0x1000dfe60` returned zero, and the factory proceeded with its four
letter draws, account and mission. The unaligned scene at `0x100120330`
published the offer with the ARC target and File Server links, one File
Server code, and the board expiry and Darwin deadlines. A native save and
reload retained the full bank, account, offer terms and both exact dates.

Linux `0x08148b50` also proceeds after `DataBank::PutData` returns
without inspecting its result. The base rule uses the existing optional
placement host. The campaign startup check fills the bank for both a
board offer and a direct assignment and checks the bank, account, grants
and deadline order.

#### Tracer when the ARC target is missing

In the [pinned Linux x86 program](#linux-act-3-campaign-through-native-reloads),
`PlotGenerator::GenerateMission_Tracer` at `0x08148b50` inserts Tracer
1.0 in the Arunmor File Server at `0x08148c20`. It draws four login
letters with bound 26, appends the account at `0x08148d0b`, and only then
looks up ARC Internal Services at `0x08148d54`. When that lookup returns
null, the compatibility check at `0x08148d7e` sends a notice and the factory
returns null. `Run_Act4Scene1` at `0x0814aee0` sends a second notice at
`0x0814af16` and returns before the faction branch.

A Ghidra emulator fixture staged a native World with an existing Arunmor
File Server and no ARC Internal Services computer. For ARC, Arunmor and
unaligned Players, the queued scene stayed pending at its exact deadline
and dispatched one second later. Each dispatch entered Act 4 scene 1 and
drew only the four login letters. The board, Player assignment list and
scheduler queue were empty after dispatch and after a native World save
and reload. The 3 Gq Tracer 1.0 executable and account survived reopening.

With the raw draws held fixed, the replay also ran the compiled mail path.
`Message::Send` at `0x08163620` stamped the current World date and
resolved the Player. `Player::GiveMessage` at `0x081661d0` passed the
message through `Agent::GiveMessage` at `0x081019e0` to the Person inbox.
The two rows have the same sender, recipient, subject and timestamp.
Their bodies contain the two distinct diagnostic source lines, factory
first and scene second. The full World reload preserves both bodies and
their order for every faction. The standalone English catalog uses generic
compatibility text for both sends.

The shipped scene's missing-target branch is covered by
`verifyTracerIssue` in `campaign-startup-contract`. The check covers
the retained program and account, two compatibility notices, and unchanged
board, assignments and scheduler sequence.

#### Tied Tracer offers and expiry

Linux `Run_Act4Scene1` at `0x0814aee0` and macOS `0x100120330` call
the Tracer factory on every dispatch. The board path calls
`CompanyUplink::CreateMission` at Linux `0x08103920` and macOS
`0x1000d4020`. The list inserts by descending date and appends offers
at a tie ahead of the first older date. Linux `Run_Act4Scene13` at
`0x08146230` uses `RemoveSpecialMission` at `0x08145250` to remove
the first matching description. Each successful removal raises Faith by
1.0 and queues scene 4. Revisions `1792877132011:57ded7a6:28` and
`1792887617858:2b0e7620:81`.

A windowed macOS 1.6.9 probe added a second Act 4 scene 1 event at the
original deadline. Both stayed queued at equality. One second later the
board held two Tracer offers with the same date and terms, each with a
different code on the same File Server. The server held two program
copies and two accounts. Reload retained the board order, the separate
grants and both pairs of expiry and Darwin deadlines. Each expiry removed
one offer in board order, increased Faith once and queued one bulletin.

The default `world.plot-scene` rule uses the repeatable delivery host and
attaches Contact terms by allocated mission ID. The startup check verifies
tied issue, first-match expiry, transfer of one selected ID, grant privacy
and both save configurations. The replacement scene applies different
Contact terms to two direct assignments for one objective. Body 133
admits repeated special offers and coexistence with active assignments.

<a id="act-4-claim-order"></a>
The Linux campaign contacts at `0x08151950` and `0x08151e90` and their
macOS counterparts at `0x100124ca0` and `0x1001233e0` check the current
Act before scanning the message body. Arunmor checks objectives 1, 2 and
3. ARC requires faction -1 for its checks and considers objectives 6,
7 and 8. Both builds use literal substring matching. Each branch checks
the resolution byte after the first matching description and exits the
scan, even if that byte suppresses the objective check. Both Act 4
contacts return one, which consumes the head before ordinary settlement.
Ghidra revisions `1792877132011:57ded7a6:28` and `1792887617858:2b0e7620:3`.

A windowed macOS 1.6.9 probe used the native issue handlers to grant
Infiltration and ShinyHammer in separate private saves. The debugger staged a
readable 30 Gq delivery for Infiltration and a stopped LAN for ShinyHammer.
Each save queued four Player reports. The first two mentioned the last
objective before one or both resolved higher-priority objectives in the
body. After reopening, each visit to `Person::Update` at `0x10013d690`
removed only the head. The assignment, balance, ratings, Player inbox, RNG
cursor and pending scene deadlines stayed as saved.

Each third report named only the last objective and paid 30,000 credits,
changed the ratings, retired the assignment and drew one bulletin deadline.
Infiltration raised Faith by 1.0 and queued scene 6. ShinyHammer reduced
Faith by 0.5 and queued scene 12. The paid state and deadline survived
reopening. The fourth report repeated the claim and was consumed silently. Ghidra
revision `1792887617858:aebc3458:3`. The debugger submitted the reports
through native mail and called the recipient update directly.

`incoming-mail-contract` saves and reopens three pending messages for
each contact. The first two supply competing descriptions in reverse
priority with the earlier objectives resolved. Each recipient update
consumes one message and preserves the rest of the world, including the
remaining queue. The third message claims the last objective alone and
produces its missing-site notice. The fixture uses synthetic company state.

The pinned Linux x86 ARC handler returns one at `0x08151eca` when the
Act 4 faction is other than -1. The macOS handler sets that return value
at `0x1001235ae` before its faction test. The recipient branches at
`0x08163afb` and `0x10013d7be` skip ordinary claims on that return.
The same fixture tests the reopened ARC report with an unaligned Player.
Its body names ShinyHammer and includes a payable ordinary deletion
claim. The reply consumes the head while preserving the ordinary assignment
and campaign state. An Act 1 control pays the same ordinary claim. With ARC
alignment in Act 4, the ShinyHammer claim reaches its missing-site notice.

#### Act 4 board deadline draws

The Linux issue scenes draw scaled R(2) hours for the board-only expiry and
scaled R(5) hours for the next scene on either path. The paired call sites
are `0x0814afa1` and `0x0814b04e` in scene 1, `0x0814ad41` and `0x0814adee`
in scene 2, and `0x0814aae1` and `0x0814ab8e` in scene 3.

When the expiry removes the outstanding offer, scenes 13 through 15 draw
scaled R(6) hours for the bulletin. Their calls are at `0x08146291`,
`0x08146181` and `0x08146071`. The direct-assignment path has no expiry draw.

#### Act 4 follow-up draws

Scenes 7, 8 and 9 use scaled R(6), R(3) and R(3) for alternate-path bulletin
hours at `0x0814a880`, `0x0814a671` and `0x0814a451`. Their next scene delays
add scaled R(12) hours at `0x0814a92d`, `0x0814a71e` and `0x0814a4fe`.
Jury calls the shared eligible-person selector at `0x08146c6c` before
choosing a bank. ShinyHammer uses one plus scaled R(10) for each file size
at `0x081469f8`, then scaled R(5) for encryption at `0x08146a0d`.

#### Act 4 reply deadline draws

The Linux completion routines use scaled `RandomNumber(6)` for the bulletin
offset after Tracer at `0x08150251`, Leader at `0x08150048`, Infiltration at
`0x0814fe1f`, Darwin at `0x0814f76b` and Jury at `0x0814f0c6`. Each adds two
hours to the result. ShinyHammer adds two hours to scaled `RandomNumber(3)`
at `0x0814ec21`. The existing reply state guards decide whether a callback
reaches the draw.

The pinned macOS 1.6.9, Windows x86 and Linux x86-64 binaries have
the same draw bounds, two-hour addition and successor scenes. The macOS
ARC and Arunmor contact routines at
`0x1001233e0` and `0x100124ca0` consume the reply at the first matching
description. A resolved match returns without calling its checker or
testing a lower-priority description.

| Reply | macOS checker | macOS draw call | Act 4 successor | Windows x86 draw call | Linux x86-64 draw call |
| --- | --- | --- | ---: | --- | --- |
| Tracer | `0x100125120` | `0x1001252b9` | 4 | `0x004a1edb` | `0x004ea46f` |
| Leader | `0x100125380` | `0x1001254b4` | 5 | `0x004a212b` | `0x004ea2a0` |
| Infiltration | `0x100125570` | `0x100125a18` | 6 | `0x004a256b` | `0x004ea0c8` |
| Darwin | `0x100123bf0` | `0x100124080` | 10 | `0x004a2c07` | `0x004e9ae3` |
| Jury | `0x1001241e0` | `0x1001247f0` | 11 | `0x004a322f` | `0x004e9524` |
| ShinyHammer | `0x1001249e0` | `0x100124b0a` | 12 | `0x004a3546` | `0x004e90d1` |

All six use the macOS scaler at `0x10011ac10` or the Linux x86-64
equivalent at `0x004df890`. Comparing adjacent bucket boundaries across
the nonnegative 31-bit input range
finds 174 raw values at bound 6 and 31 at bound 3 where those builds
schedule the bulletin one hour later than Linux x86 on the same draw. For example,
raw value 357,913,937 produces a two-hour Tracer delay in Linux x86 and
a three-hour delay on macOS. Raw value 715,827,873 gives the same two
delays for ShinyHammer. The scalers cap the maximum delays at
seven and four hours, respectively.

Windows uses its capped 15-bit scaler at `0x0048cb70`. Replaying
all 32,768 input values shows that substituting divisor 32,768 moves the
transition at sample 21,845 one sample later for both bounds. It also
moves the transition at 27,306 for bound 6. The maximum relative delays
are still seven and four hours.

The Windows and Linux x86-64 Leader checkers compare the saved
infection value with zero at `0x004a2070` and `0x004ea1f1`.
The Windows x87 parity branch and Linux SSE carry branch both
reject negative and unordered values. A compiled macOS probe
ran the two instruction sequences with negative, signed-zero,
positive and NaN inputs. The saved value can qualify when the
computer is offline.

The base reply rule uses the Linux x86 integer-scaled result for these
bounds. Twenty host checks exercised both delay extremes and the
resolved guard for every claim, plus Leader's negative and unordered
cases. This check compares callback instructions and replays the
[bounded arithmetic](session-start-date.md#bounded-draw-arithmetic-across-builds).
It does not execute the six retail replies at the rounding boundaries.

<a id="tracer-outcomes"></a>

In Linux revision `1792877132011:57ded7a6:15`, the Act 4 branch in
`PlayerContactsARUNMOR` `0x08151950` searches the body with `strstr` using
entry 1 from `SpecialMissionDescription` `0x08143fe0`. That entry at
`0x08205d84` points to a full installation description at `0x081c9a7c`.
The caller checks byte `+0x194` before invoking `IsMissionComplete_Tracer`
`0x08150110`. A missing target sends the compatibility notice. A different
saved run address sends a retry. On an address match the handler sends the
confirmation before setting that byte, adding 1.0 to Faith and settling
objective 1. It schedules `(4, 4)` after `RandomNumber(6) + 2` hours. The
confirmation and deadline do not depend on having an active assignment.

`Run_Act4Scene13` `0x08146230` calls `RemoveSpecialMission` `0x08145250`,
which searches the Uplink board by the same description. If it finds a row,
the scene removes it, schedules `(4, 4)` after `RandomNumber(6)` hours,
sets the same byte and adds 1.0 to Faith. It never pays the Player or sets
the completion bit. A prior acceptance removes the board row and leaves
this path with no work beyond the normal phase change.

`Run_Act4Scene4` `0x08145dd0` constructs one bulletin about the ARC Internal
Services intrusion. It leaves the type at the zero set by `News::News`
`0x08106a40` and publishes via `CompanyUplink::CreateNews` `0x08103730`. It
draws no random value and schedules no event.

Standalone uses the authored installation description, existing objective ID
and the base campaign key `tracer-resolved`. The campaign startup check
reopens the accepted assignment, authenticates with its File Server grant
and uses File Copier to transfer the issued Tracer through gateway memory.
It connects through ARC's public access server. The fixture supplies ARC
administrator credentials, Connection Analysis and Firewall Bypass. The
ARC Console records the address and conceals the uploaded copy. After
reopening, the check submits the installation claim through mail and
verifies notice order, rewards and the bulletin from the settled save.
Separate branches check expiry before and after board acceptance.
Replacement fixtures check ordered reply publication and removal of a
separately authored board offer.

`GenerateMission_CounterAttack`
`0x08147850` resolves the existing file server, formats its bank and inserts
two executable rows. The first has version 1.0 and the second takes the
campaign version from `PlotGenerator+0x254`. Grants reference that same server.
Selected program delivery uses the common factory, file bank, account and
notice mechanisms. It publishes only after the full scene validates.

#### macOS Tracer direct issue and settlement

A windowed macOS 1.6.9 probe used `/macOS/Uplink` revision
`1792887617858:2b0e7620:3` and a copy of the
[Act 3 checkpoint](#macos-arunmor-incident-and-services-update). With the
faction set to Arunmor, the probe followed the scene queue to Act 4 scene 1
at `0x100120330`. The factory at `0x100126b10` stocked Arunmor's File Server
with the 3 Gq Tracer 1.0. The direct assignment retained two links and one
code, difficulty 10, a payment of 10,000 and a ceiling of 11,000. Reload
retained the assignment, the program and the scene 7 deadline. This run had
a 98-hour deadline for scene 7 and no Tracer board offer or expiry event.

The probe submitted the raw description through Arunmor's contact at
`0x100124ca0`. The handler at `0x100125120` sent a retry both before any
installation and after the probe used the native address setter at
`0x100126ad0` to record Arunmor's File Server. An ARC Internal Services
address survived reload and qualified. The reply confirmed first, added
1.0 to Faith, set the resolution byte and completion bit, and paid
10,000 credits while retiring the assignment. The scene 4 deadline was
five hours later in this run. A duplicate claim left the balance and queue
unchanged and appended no mail.

A fresh windowed process reopened the settled save. At one second past
the retained deadline, scene 4 at `0x1001209c0` published one type-0
bulletin through `0x1000d4fd0`. The retail probe staged the faction and
called the address setter and reply handler through the debugger. The
standalone check above exercises the file transfer and Console installation.

The generated-first-save campaign test follows the accepted counteroffer
through its saved Act 3 deadlines to direct Tracer issuance. It checks
the absence of a board offer and expiry, reopens with the File Server
grant, and installs the issued program through File Copier and Console.
Reopening with the claim queued preserves the ARC run address. The reply
pays objective 1, advances Faith by 1.0, and schedules the scene 4 report
without moving scene 7. The test advances the clock to saved deadlines and
supplies the target's fixture credentials and bypass equipment.

#### macOS Tracer expiry and Leader handoff

A windowed macOS 1.6.9 probe loaded the
[Tracer board checkpoint](#macos-tracer-on-a-full-file-server) and
advanced the clock to one second after each saved deadline. On the
unaligned branch, Darwin scene 7 at `0x100120b70` raised Revelation
from 1.0 to 3.0 and queued scenes 10 and 2 in that insertion order.
The scene 10 bulletin ran first, with the Tracer offer still on the board.

Scene 13 at `0x100121360` removed the offer through `0x1001230f0`,
set the resolution byte at plot offset `+0x198`, and raised Faith
from 0.2 to 1.2. Its scene 4 bulletin then ran before the pending
scene 2. The Arunmor File Server had 100 occupied units and program
placement returned zero. Scene 2 at `0x100120560` still issued Leader.
Native reload retained the Leader offer, the two program versions, both
resolution bytes and the exact scene 8 and scene 14 deadlines.

A replay through the bundled Lua rules supplied the captured hour
draws and a full delivery bank through test hosts. It matched the
board transitions, versions and all five successor dates.

#### Completed missions in retail Status

In `/Linux/uplink.bin.x86` at revision `1792877132011:57ded7a6:28`,
`StatusInterface::Create` at `0x0807ed80` checks completion bits 0 through 15
in ascending order through `PlotGenerator::PlayerCompletedSpecialMission`
at `0x08143f20`. Each set bit registers one award. The control ID contains
the objective number, while its position uses the count of earlier awards.
`SpecialMissionTitle` at `0x08144070` reads the same title table used by
the [ending report](obituary-ui.md). The award control format is referenced
by Create and Remove. The award captions come from the opening snapshot.

The [standalone Status pane](../content/sessions.md#completed-missions-in-status)
uses two columns of text and shares the existing `obituary.award.*` names.
`desktop.status.heading.completed` labels the section.

<a id="special-assignment-settlement"></a>
`PlotGenerator::PlayerCompletedSpecialMission` at `0x08143f20` reads the
32-bit completion word at `PlotGenerator+0x270`. The x86 bit calculation
masks the shift index with `0x1f`. `PlayerCompletesSpecialMission` at
`0x0814e6d0` scans the Player's assignments in list order for a matching
special-mission description. It returns when the assignment is absent.
On a match, it applies the saved signed payment and the difficulty to
Uplink score, removes the assignment, and sets the selected bit even if
that bit was already set. It applies negative difficulty to Neuromancer
score if the raw contact is
`internal@ARC.net`, and positive difficulty otherwise. `Run_Act4Scene1`
at `0x0814aee0` calls `GenerateMission_Tracer` and has both an
`Agent::GiveMission` branch and a `CompanyUplink::CreateMission` branch.
Read-only recovery used the pinned Linux program `/Linux/uplink.bin.x86`,
variant `default`, at revision `1792877132011:57ded7a6:3`.

Standalone settlement identifies assignments by saved objective number so
localized descriptions can change. It accepts explicit numbers 0 through 31
and lets the selected rule specify the Neuromancer direction. For the shipped
campaign's fixed awards, the mail, GrandTour and CounterAttack rules use the
saved contact and match `internal@ARC.net` byte for byte. The macOS counterpart at
`0x100122a20` compares that same field and address. Direct Player assignment
and settlement are available to selected scenes and replies. The
[board ownership check](#campaign-board-placement) covers the separation
from ordinary NPC uptake.
[Host and save contract](../content/sessions.md#special-assignments)

##### Campaign mail fallthrough and compound claims

The pinned Linux x86 ARC and Arunmor handlers at `0x08151e90` and
`0x08151950` return zero in Acts 1, 5 and 6. ARC also returns zero in
Act 3. The macOS 1.6.9 handlers at `0x1001233e0` and `0x100124ca0`
have the same act gates and zero returns. The recipient update at
`0x08163a20` or `0x10013d690` uses that result to enter the ordinary
mission scan for the same message. In Act 3, Arunmor consumes the head
even when the attachment does not qualify.

A headless Linux x86 replay sends an ordinary named-file deletion claim
to each faction address. The compiled recipient runs the faction gate
and, when it returns zero, runs the ordinary checker. The fixture queues
a second report and captures reply and credit calls. It checks the
handler return, assignment list, rating, campaign phase and remaining
mail after each visit.

Both factions allow the ordinary claim in Act 1, Act 2 scene 4, and
Acts 5 and 6. At Act 2 scene 3 without an attachment, Arunmor also lets
it through. In Act 3 scene 2, the ARC recipient settles the ordinary claim
and the Arunmor recipient consumes the report. In Act 4 both consume the
report and leave the assignment pending, for matching and neutral faction
alignments. Each visit leaves the second report queued. The standalone
`incoming-mail-contract` checks the same 15 cases after reopening the
two-message queue.

In Act 4 the Linux Arunmor handler searches for Tracer, Leader
and Infiltration in that order. The aligned ARC handler checks Darwin,
Jury and ShinyHammer in order. The first match reaches its resolution
guard. A recorded resolution consumes the message without trying a
later match. ARC also consumes Act 4 mail before looking at the body
when the Player is outside its faction.

Twenty local Lua checks exercised the bundled reply rule with synthetic
host calls. They covered the inactive-act and late Act 2 returns, the
Act 3 attachment gate, and the six Act 4 descriptions. Both compound
claims put the earlier objective's description last in the message,
with its resolution already set and a later objective open. Only the
first objective in handler order was checked for settlement. The
cases assert the handler return and host call sequence. The
[recipient update](#last-purchase-before-act-4) supplies the separate
world and save ordering evidence.

###### Compound Act 4 replies through the retail inbox

The pinned GOG Linux x86 program `/Linux/uplink.bin.x86` ran
`Person::Update` at `0x08163a20` in Ghidra with three Player replies
queued at each faction recipient.
The fixture modeled the inbox list, the world lookups and delivery of
outgoing mail. It used each description returned by
`SpecialMissionDescription` at `0x08143fe0`.

The replies listed all three objectives in reverse handler order, then
the last two in reverse order, then only the last objective. Tracer and
Leader were already resolved for Arunmor. Darwin and Jury were already
resolved for ARC. Each update retired only the head. The Arunmor
handler at `0x08151950` checked objective 1 on the first visit, 1 and 2
on the second, and 1, 2 and 3 on the third. The ARC handler at
`0x08151e90` checked 6, then 6 and 7, then 6, 7 and 8. Each of the
first two visits returned handled without a reply. The third reached
the missing-site check and sent one `Problems` notice to the Player
at the update date. The notice named source line 3932 for Infiltration
and 4385 for ShinyHammer. An unaligned ARC case returned handled before
any objective lookup. All seven visits preserved the campaign state and
made no ordinary assignment scan, award, draw or scheduler insertion.

The standalone `incoming-mail-contract` interleaves the saved Player
inbox head with two queued submissions. It reopens after each delivery
and checks that resolved objectives consume replies silently, the
ordinary assignment remains pending, and the final claim sends a dated
compatibility notice. The native run staged the in-game inbox in memory.

###### Compound Act 4 replies after native inbox reload

A second replay used the same pinned Linux program and called
`Person::GiveMessage` at `0x081645f0` to fill each recipient's inbox. It inserted
a non-Player copy of the final claim between the first and second Player
reports. All four messages had the same timestamp and subjects that would sort
in a different order. Native `Person::Save` and `Person::Load` at
`0x08163d60` and `0x08163f10` carried the inbox through the native list and
`Message::Save` / `Message::Load` codecs. A fresh emulator reopened the Person
records before each update.

On both faction paths, the reopened list preserved every envelope in insertion
order. Each update retired one head. The first two Player reports stopped at
their resolved objective as in the in-memory replay. The intervening non-Player
copy retired without entering either campaign handler. The last Player report
reached the missing-site branch. Another fresh emulator reopened the empty
recipient inbox and the single dated compatibility notice in the Player inbox.
The neutral ARC case consumed its reopened claim without evaluating any
objective. All nine visits left campaign state intact and made no ordinary
assignment scan, draw, award or scheduler insertion.

The fixture supplied the campaign phase, clock and world lookups and used
in-memory file I/O for the native Person payloads. The standalone
`incoming-mail-contract` checks the three Player reports across the standalone
submission queue and saved inbox head, with a non-Player copy of the final
claim in between. Both faction cases round-trip the record after each delivery
and check that retiring the copy produces no reply or other world effect.

##### Act 4 settlement with completion already recorded

Linux x86 `PlayerContactsARUNMOR` (`0x08151950`) and
`PlayerContactsARC` (`0x08151e90`) select the first matching claim
and check its separate resolution byte at offsets `0x194` through
`0x199`. All six successful checks call
`PlayerCompletesSpecialMission` at `0x0814e6d0`. The helper selects the
first matching assignment even when its completion bit is set. These
paths were rechecked at revision `1792877132011:0c9fe5fc:3`.

A debugger-staged macOS 1.6.9 probe in a 1024 × 796 window set Darwin's
completion bit and left the resolution byte clear. It saved and reopened
the assignment, a 45 Gq readable delivery and the queued claim. The
mailbox update at `0x10013d690` called the claim path and paid 15,000,
applied both score changes, raised Revelation by 1.0 and removed the
assignment. It set the resolution byte and used one RNG draw for the
scene 10 deadline. The effects survived save and reopen. A duplicate
claim then consumed the mail without a second award, notice or draw.

The six bundled Act 4 replies use `complete_repeatable_special` to
settle by saved objective in assignment order. Each reply keeps its
existing resolution guard. The campaign startup check covers Leader
with completion recorded and Darwin after reopening a pending claim
with the same saved state.

<a id="darwin-assignment"></a>
`Run_Act4Scene7` at `0x0814a820` in Linux revision
`1792877132011:57ded7a6:15` tests the faction at `+0x190`. Faction -1 calls
`GenerateMission_Darwin` `0x08147130` and gives the result directly to the
Player. The factory resolves the registered LAN name from
`GenerateLANName` `0x0813f6e0` before creating or reusing the ARC File
Server. A missing LAN fires compatibility checks in the factory and its
caller. It makes no account and schedules no event.

The factory draws four `RandomNumber(26)` letters, places them in reverse
order after `temp`, and adds a `darwin` password account with security 3.
`Computer::SetCompanyName` `0x0810b4b0` confirms the filename prefix bytes
at `Computer+0x54..0x57` are the first four bytes of the company field.
For rows 0 through 8 the factory builds `%c%c%c%c-DARWIN %d.dat` and calls
`Data::SetDetails(1, 10, 5, 0, 1.0, 0)`. `FindValidPlacement` `0x08111b80`
precedes `DataBank::SetSize` `0x08112480` when space is needed. Growth uses
the file size. Objective 6 links the LAN first and the File Server second,
with one code for the File Server. The assignment uses difficulty 10 and
payment 15,000 with maximum `-1` at `SetPayment`, which keeps the same ceiling.

For other factions the scene sets byte `+0x197`, adds 2.0 to Revelation at
`+0x250` and schedules `(4, 10)` after `RandomNumber(6)` hours. Both successful
paths then schedule `(4, 2)` after four days and `RandomNumber(12)` hours.
The base pack stores the resolution fact in `darwin-resolved` and uses the
existing [File Server and assignment contracts](../content/sessions.md#darwin-assignment).
The startup fixture checks fragmented bank growth, existing files, grant
order, timing and saved reopening. The console fixture covers a replacement
rule's file and direct delivery assignment.

##### Darwin issuance when the research site is missing

A read-only replay of the pinned GOG Linux x86 executable invoked
`RunPlotSceneEvent::Run` `0x0816dc00` with Act 4 scene 7, faction -1 and no
Darwin research LAN in the computer index. The compiled factory at
`0x08147130` looked up the generated LAN name and returned null. The event
entered phase 4.7 without setting the resolution flag or changing the
program version. The File Server constructor, random sampler, Player
assignment and scheduler insertion were never reached.

The compatibility checks sent two notices through `Message::Send`
`0x08163620`. The first body identified the missing site check at source
line 3512. The second identified the scene's failed issuance check at line
2278. Both came from the same sender, carried the same subject and were
stamped with the current world date. The replay captured the two inserts
into the Player inbox in that order. It then ran `Message::Save`
`0x08162cb0` and `Message::Load` `0x08162d60` on both records through an
in-memory file adapter and compared the reopened envelopes, bodies and dates.

The standalone `campaign-startup-contract` removes the canonical site name
from a generated world, verifies the callback consumes its pending event
without changing the other deadlines, and reopens both notices from a saved
profile. The standalone English catalog uses the same compatibility body
for both notices.

#### Paired Darwin assignments

Linux Act 4 scene 7 at `0x0814a820` and macOS at `0x100120b70` call
the Darwin factory on every ARC dispatch. Both give the result directly
to the Player and queue the common successor. The factories
(`0x08147130` and `0x100128580`) append the account and nine files.
Neither scene tests for an existing assignment. The inspected revisions
are `1792877132011:57ded7a6:28` and `1792887617858:2b0e7620:81`.

A windowed macOS 1.6.9 probe reopened the
[tied Tracer board save](#tied-tracer-offers-and-expiry) and selected ARC
alignment before the two saved Act 4 scene 7 deadlines. Both issues
appended their own assignment, login and nine encrypted fragments.
Reopening preserved the 18 fragments, both assignments and both Act 4
scene 2 deadlines. The probe staged five readable copies on the ARC File
Server and invoked the native reply at `0x1001233e0`. The first assignment
paid 15,000 credits and Revelation increased by 1.0. A repeated claim
after reopening preserved the second assignment and the first bulletin
deadline.

The bundled `world.plot-scene` uses
`issue_repeatable_credentialed_delivery` for direct issues with the
existing `org.hackerelite.base:plot.darwin.*` catalog entries. The
campaign startup check follows both issues through reopening and checks
first-assignment settlement and repeat claim handling.

<a id="darwin-delivery-reply"></a>
In Linux revision `1792877132011:57ded7a6:15`, `PlayerContactsARC`
`0x08151e90` requires act 4, faction -1 and a body match against
`SpecialMissionDescription(6)`. The table entry at `0x08205d98` supplies the
description. The handler checks byte `+0x197` before calling
`IsMissionComplete_Darwin` `0x0814f3c0`. The completion routine resolves
the named ARC File Server, scans the physical bank in order, and takes each
readable index only once. A missing server sends the compatibility notice.
An empty total sends ARC's retry. The scan never consumes a file.

The positive path sends the Player's name and total in its confirmation
before setting `+0x197` and paying objective 6. `FDIV` at `0x0814f6d7`
uses the binary32 constant 90.0 at `0x081ade7c`. The function doubles
the quotient and sets x87 truncation before `FISTP` at `0x0814f705`.
Thus nonnegative delivered Gq adds `total // 45` to Revelation. A positive
total below 45 still pays the assignment. The macOS checker at
`0x100123bf0` divides by 90.0 in binary32 at `0x100124014`, doubles the
quotient and truncates at `0x100124020`. Both calculations give zero at
44 Gq and one at 45 Gq. The function schedules scene 10
after `RandomNumber(6) + 2` hours. `Run_Act4Scene10` `0x08145b90`
publishes one default-type bulletin through `CompanyUplink::CreateNews`
and schedules no event.

The [base reply](../content/mail.md#darwin-delivery-reply) uses the authored
description and skips malformed index fields. It preserves unknown historical
program versions. Startup checks encrypted and missing deliveries, staged
readable copies from issued fragments, duplicate and malformed indices, the
full reward at 10 Gq, and publication of the 50 Gq claim and bulletin after
reopening. Two saved claims use a renamed, compressed fragment at 44 and
45 Gq. The marker can appear after the index, and `%d` assigns the signed
index before the literal `.dat` is matched. The scan checks encryption and
leaves compression and file contents intact. The incoming-mail check uses a
replacement's data report.
The main-server contract issues Darwin on a synthetic LAN, copies five
issued fragments, decrypts them in gateway memory and uploads them with
the mission's File Server login. The fixture closes Voice Analyser after
authentication so its window leaves the Memory rows exposed. It scrolls
both the remote Files and gateway Memory panes to reach the fragments.
Its 50 Gq claim earns the saved payment and raises Revelation by one.
Reopening preserves the paid session.

#### macOS Darwin issue and settlement

Windowed macOS retail 1.6.9 at revision `1792887617858:2b0e7620:3` opened
the [saved Act 4 checkpoint](#macos-tracer-on-a-full-file-server) with
the faction set to ARC for the probe. The scheduler dispatched scene 7
at `0x100120b70`. Its factory (`0x100128580`) placed nine 10 Gq files
at encryption level 5 on the Darwin LAN. The assigned payment and
ceiling were both 15,000 credits at difficulty 10. Scene 2 remained
scheduled after the four-day advance and hour draw.

The probe staged copies in the ARC File Server using the native bank
routines and invoked the reply handler (`0x1001233e0`). An
encrypted-only submission produced a retry and left the assignment open.
The saved delivery held that encrypted copy, five readable indices and a
readable duplicate. After reload, the confirmation from `0x100123bf0`
reported 50 Gq and the bank retained all seven files. The claim raised
Revelation by 1.0, paid 15,000 credits, set objective 6 and removed the
assignment. A second reply was consumed without another payment, notice
or deadline. Reload kept the award and the scene 10 deadline, which
dispatched one type-0 bulletin through `0x1001211b0`. The standalone
main-server check above covers the player-operated transfer and decryption.

##### Generated ARC delivery

Read-only Ghidra checks on the pinned Linux x86 and macOS programs
confirmed the issue and payment paths. Linux scene 7 at `0x0814a820`
calls the factory at `0x08147130`. The Linux and macOS payment checkers
at `0x0814f3c0` and `0x100123bf0` count readable fragments in the
delivery bank before settling objective 6.

The generated ARC run branches at its saved Darwin assignment after
settling Maiden Flight on the same campaign. It places five readable
copies of the issued fragments on the ARC File Server and reopens with
the claim queued. The next live update confirms 50 Gq, pays 15,000
credits, retires the assignment and raises Revelation by 1.0. A further
reopen keeps the award, the delivery bank and both deadlines. The
bulletin runs after its deadline and leaves Leader queued. This check
advances directly to the saved plot dates with ordinary deadlines
parked. The LAN journey checks transfer and decryption separately.

##### macOS ARC continuation from Maiden Flight through Jury

The windowed macOS 1.6.9 replay reopened the paid
[Maiden Flight save](#maiden-flight-through-the-native-console-and-arc-inbox)
in a private profile. The executable used for the probe had SHA-256
`4c3ce647a1c1d7106d0f4f6056d60fed7bb7a3230a340274a813668c2ca52a22`.
The input save had SHA-256
`4119a4b2e4c3a225ed92ed3a9776c777dd66676a32adf85d77f75b8bf601249f`.
The probe seeded the process RNG at the start of each scene batch and
advanced the clock to the dates already recorded in the save. The native
scheduler at `0x1001427f0` held each scene at equality and dispatched it
one second later. Other due world callbacks could run on those passes.
The saved faction, awards and deadlines carried forward between processes.

The scheduler ran the leftover Act 2 launch and counteroffer deadlines,
then Act 3 scenes 1–4 and Act 4 scenes 1 and 7. Darwin added nine encrypted
fragments, granted both delivery links and left scene 4.2 queued. After
reopening, the probe used the native file copy and insert routines to stage
five readable fragments on the granted ARC File Server. Submitting the
assignment description through `Message::Send` and ARC's `Person::Update`
paid 15,000 credits, set objective 6, retired the assignment and raised
Revelation from 0.7 to 1.7. The five copies, the scene 4.10 bulletin
deadline and the original scene 4.2 deadline survived reopening.

The scheduler dispatched scenes 4.10, 4.2 and 4.8 from that paid save.
Jury's factory at `0x100128cd0` produced a 20,000-credit difficulty-10
assignment with the bank and home links in that order. Reopening retained
the selected person, bank, prior awards and scene 4.3 deadline. The probe
published a type-2 arrest article with the selected person's raw name and
the saved bank address, then sent a report through the same ARC inbox.
The native reply at `0x1001241e0` paid 20,000 credits, set objective 7,
retired the assignment and left Faith at the 0.2 floor. Fresh reload
retained all three awards, with a balance of 57,700 credits. Scene 4.11
published a type-0 bulletin and preserved scene 4.3's original date.

The replay covers native scheduling, inbox settlement and save continuity.
It stages the readable files and arrest article, and advances the clock at
the scheduler boundary. The [generated Darwin delivery](#generated-arc-delivery)
and [Jury continuation](#generated-arc-jury-continuation) cover standalone.

##### Darwin delivery order and the 45 Gq boundary

The Linux x86 delivery checker at `0x0814f3c0` reads the file array
through `DataBank::GetDataFile` at Ghidra revision
`1792877132011:0c9fe5fc:3`. The macOS checker at `0x100123bf0`
does the same through `0x1000e0ac0`. These indices count file records
independently of the bank's memory positions.

A windowed macOS 1.6.9 probe staged objective 6 and an offline ARC
File Server. It placed an encrypted part 9 first in the file array,
a renamed readable part 9 second at memory offset 55, and another
readable part 9 third at memory offset zero. The first readable part
was compressed and its title had a signed index and a suffix other
than `.dat`. The queued claim and bank survived reload before the
ARC mailbox update at `0x10013d690`.

| First readable record | Later copy at offset zero | Result |
| ---: | ---: | --- |
| 0 Gq | 45 Gq | Retry notice. Assignment, Revelation and queue remain. |
| 44 Gq | 45 Gq | Full 15,000-credit settlement. Revelation stays at 1.5. |
| 45 Gq | 44 Gq | Full 15,000-credit settlement. Revelation rises from 1.5 to 2.5. |

The two successful notices reported the size of the first readable
record. Each used one draw for the scene 10 deadline. The retry used no
draw. The three records, their memory positions, the offline flag and
the resulting notices, award state and deadlines survived reload.
The [standalone campaign check](../../tests/session_startup.cpp)
round-trips the same delivery cases. The retail probe staged the
assignment and files and called the mailbox update directly.

###### Linux Darwin replies at the 45 Gq boundary

The pinned Linux x86 replay called `PlayerContactsARC` at `0x08151e90`
with objective 6 assigned, Revelation 1.5 and the three delivery
rows above. The compiled scan at `0x0814f3c0` counted the first
readable part 9 in file-array order. Standalone reopened the queued
claim with the same bank layout and dispatched it through session mail.

The zero-size part produced a retry, consumed no draw and kept the
assignment. The 44 and 45 Gq cases each paid 15,000 credits and
retired the assignment. The 44 Gq case kept Revelation at 1.5.
The 45 Gq case raised it to 2.5. The emulated `FISTP` at `0x0814f705`
initially rounded the 44 Gq result up to one. Applying the instruction's
explicit x87 truncation mode restored the zero gain. Both paid cases
used one draw and queued scene 10 at 02:00:20 on 1 May 2010.

Fresh headless processes read the native plot and scheduler payloads
through the compiled loaders and retained the resolution, version,
objective mask and bulletin. The standalone profiles reopened with
the same campaign results and unchanged delivery rows. The retry
kept 2,400 credits. Both paid profiles reopened at 17,400 credits.

<a id="arunmor-controlled-test"></a>
In Linux revision `1792877132011:57ded7a6:15`, `Run_Act4Scene2`
`0x0814ac80` calls `GenerateMission_TakeMeToYourLeader` `0x08148520`.
The factory resolves Arunmor Internal Services first and the existing Arunmor
File Server second. It publishes a compatibility notice for a missing site,
then returns null and the caller publishes another. After resolving both, it
passes Revelation with `Data::SetDetails(2, 3, 0, 0, 1.0, 0)` to
`DataBank::PutData` `0x08112540`. That function returns false if it cannot
place the file. The factory ignores the return and continues without growing
or replacing the bank.

The factory draws four `RandomNumber(26)` letters in reverse order for the
`temp` suffix and adds the `takemetoyourleader` account with security 3.
Objective 2 has difficulty 10, payments 30,000 and 33,000, listing rank 10
and automatic acceptance rank 99. It grants the target link, File Server link
and only the code for the File Server. Faction +1 takes the direct assignment.
Other factions post it to the board and queue `(4, 14)` after seven days plus
`RandomNumber(2)` hours. Both successful paths queue `(4, 8)` after four days
plus `RandomNumber(5)` hours, with the board deadline drawing first.

The [base scene](../content/sessions.md#arunmors-controlled-test) uses the
existing server bank and grant mechanisms. The campaign check covers the
faction split, missing sites, full bank, credentialed briefing, draw order
and reopening. The console fixture checks optional placement and a
credentialed offer from a replacement provider.

<a id="arunmor-controlled-test-reply"></a>
In Linux revision `1792877132011:57ded7a6:15`, `PlayerContactsARUNMOR`
`0x08151950` handles the objective 2 description in an Act 4 mail body
after checking objective 1. It checks the objective 2 resolution byte at
`+0x195` before calling `IsMissionComplete_TakeMeToYourLeader`
`0x0814ff20`. The check resolves Arunmor Internal Services by name and
sends a compatibility notice when it cannot find the site.
At `0x0814ff82..0x0814ff91`, the x87 compare against zero branches on
carry for below or unordered, so a known zero qualifies. It reads the
computer's infection float at `+0xb8`. The branch has no faction, file,
attachment or log requirement.

The successful reply calls `PlayerCompletesSpecialMission(2)` before the
Arunmor confirmation. It sets the resolution byte, raises Faith by 1.0 and
queues `(4, 5)` after `RandomNumber(6) + 2` hours. Settlement uses the active
assignment's saved payment and difficulty and increases both ratings.
Confirmation and progression also run when there is no assignment to settle.

`Run_Act4Scene14` `0x08146120` searches the board through
`RemoveSpecialMission(2)`. Only a removed offer causes it to queue
`(4, 5)` after `RandomNumber(6)` hours, set the resolution byte and add
1.0 to Faith. The dispatcher changes the phase even if there is no offer.
`Run_Act4Scene5` `0x08145d10` publishes one news article about the arrest
of ARC's chief through `CompanyUplink::CreateNews`. It uses the news
constructor's default type 0 and draws no random value or successor.

The [default reply](../content/mail.md#arunmors-controlled-test-reply) and
[scene provider](../content/sessions.md#arunmors-controlled-test) use the
existing hosts. The campaign fixture checks the known-zero and unknown
values, missing site, Tracer priority, board removal, mail settlement order
and bulletin after reopening.

#### macOS Leader issue and settlement

A windowed macOS 1.6.9 probe at revision `1792887617858:2b0e7620:3`
reopened the [settled Tracer checkpoint](#macos-tracer-direct-issue-and-settlement)
and dispatched its saved Act 4 deadlines through `0x1001427f0`. Scene 2
(`0x100120560`) remained queued at equality. One second later it called
the factory at `0x100127320` and granted objective 2 directly to the
Arunmor ally. Issuance added one account to Arunmor's File Server. Native
reload retained the 3 Gq Revelation 1.0 executable, the briefing login,
the two mission links and the single File Server code. The scene 8
deadline was 98 hours after dispatch. The direct grant left no scene 14
deadline.

The debugger submitted a matching reply body to `0x100124ca0`, which
called the objective check at `0x100125380`. A staged negative infection
value consumed the reply without an award, notice or follow-up. At
zero, the same reply paid 30,000, added 10 to each raw rating, removed the
assignment and set the objective and resolution flags. It raised Faith by
1.0 and queued scene 5 seven hours later. A repeat had no effect. Reload
retained both deadlines and the award. Scene 5 (`0x100120a50`) published
one type-0 arrest bulletin at deadline plus one second.

A second branch staged the unaligned faction before scene 7. Scene 2 listed
the offer for that faction. Submitting the zero-infection claim before
acceptance sent the confirmation, raised Faith and queued scene 5. It
kept the board offer and its expiry deadline. Balance, ratings and the
objective completion flag stayed at their prior values.

After a native reload, the first scene 5 ran with the offer still on the
board. At scene 14's exact deadline the offer was still present. One second
later, scene 14 at `0x100121470` removed it, added another 1.0 to Faith
and queued a second scene 5 two hours after dispatch. The expiry uses
`0x1001230f0` to remove objective 2 from the board and does not check the
resolution byte before raising Faith. Linux `0x08146120` has the same gate.
The probe reopened with the offer gone, the second deadline intact and
the objective completion bit still clear. The debugger supplied the reply,
infection value and clock advances. `campaign-startup-contract` checks
the pre-acceptance reply and dispatches the retained expiry on a reopened
standalone candidate with other events isolated.

##### Queued Leader claims for an offline target

Windowed macOS 1.6.9 issued Leader through Act 4 scene 2 and queued
four matching claims for the Arunmor mailbox. Each claim ran through
the mailbox update at `0x10013d690`. The probe stopped the named
Internal Services computer, staged its stored infection value, and
saved and reloaded before processing each distinct case.

The Leader checker compares the saved binary32 value with zero at
`0x1001253c9`. The mailbox silently consumed both claims with negative
or unordered values. Each visit removed only the head claim and left the assignment,
inbox, scores, deadline queue and RNG cursor unchanged. With the same
computer offline and its stored infection value at 3.0, the next claim
paid 30,000 credits, added 10 to each raw score, removed the assignment,
marked objective 2 resolved and raised Faith from 2.0 to 3.0. A rating
notice preceded the campaign confirmation. One RNG draw selected the
scene 5 deadline. The saved computer stayed offline with its original
infection value. The last queued claim was consumed after another
reload with the award, notices and deadline intact.

The [standalone check](../../tests/incoming_mail.cpp) uses its saved
unknown infection field for the silent case, then round-trips the
positive value on the offline computer and the later claim. It checks
the promotion and confirmation order and the exact one-draw deadline.
The retail probe staged the infection values and called the mailbox
update directly.

###### Linux Leader replies for an offline target

The pinned GOG Linux x86 replay entered `PlayerContactsARUNMOR` at
`0x08151950` with one objective 2 assignment and the Arunmor Internal
Services computer offline. The compiled checker at `0x0814ff20` read the
saved infection value. A negative value and a NaN each consumed the reply
silently and left the assignment, Faith 2.0 and the queue intact, with no
award or draw. A known zero and a positive value of 3.0 each paid 30,000
credits, added 10 to each raw score, retired objective 2 and raised Faith to
3.0. Each paid claim consumed one draw and preserved the target's offline
flag and original infection bits. Repeating the reply had no effect. The
adapters supplied world and mission lookups and captured payment, score and
mail operations.

A fresh process loaded the native plot and scheduler payloads. The two
paid cases retained the completion and resolution flags and one pending
scene 4/5. The scheduler held it at 11:00:20 on 24 May 2010 and published
one type-0 arrest bulletin at 11:00:21. The two silent cases reopened with
no pending plot event. Standalone's `incoming-mail-contract` verifies the
saved unknown and positive cases through the ordered mailbox. Its
`campaign-startup-contract` also checks known-zero settlement.

<a id="arc-jury-assignment"></a>
In Linux revision `1792877132011:57ded7a6:15`, `Run_Act4Scene8`
`0x0814a600` calls `GenerateMission_SaveItForTheJury` `0x08146c60` for
faction -1 and gives the returned assignment directly to the Player. The
factory calls `GetRandomPerson` `0x08156ed0` before anything else. That
function walks the person-name preorder, keeps entries with targetable
byte `+0x220` and status zero, and draws once. An empty eligible pool
calls the ordinary `GeneratePerson` `0x08156cc0`. The factory saves the
selected name at `+0x19a` and looks up the exact generated personal-computer
name from `NameGenerator::GeneratePersonalComputerName` `0x0813f660`.

Only after resolving that home does the factory call `GetRandomComputer(8)`
`0x0815a0d0`. It looks up each name-index entry and retains the type-mask
match when running, targetable and outside Government. The bank and
fallback company slot use the [scaled selector](financial-missions.md#financial-account-selection).
An empty pool calls
`GetRandomCompany` `0x08154c80` and `GenerateComputer` `0x0815a050`,
which dispatches mask 8 to the public bank constructor. The company draw
uses the full name index and rejects Player, Government, Uplink, Sample
Company, the three plot companies and type zero. The factory saves the bank
address at `+0x21a`. The assignment uses description slot 7, mission type 0,
difficulty 10 and 20,000 credits, with no second payment term. It grants the
bank and home links in order and creates no access code. Native assertions
guard missing objects. The standalone scene reports a compatibility notice
if the input is missing or there is no eligible fallback company.

Other factions set the objective 7 resolution byte at `+0x198`, lower Faith
by 1.0 with a documented 0.2 floor, and queue `(4, 11)` after one
`RandomNumber(3)` hour draw. The common successor `(4, 3)` follows after
four days and a separate `RandomNumber(12)` hour draw.

The [default scene](../content/sessions.md#arcs-jury-assignment) selects
through ordered facts and captures the person's name before checking the
home. It stores the bank address and the legacy ID under the base campaign
owner. The startup check covers the three faction paths,
selection order, missing home and reopening the assignment. Its empty-pool
success case admits owners free to create a named bank. The born person's account
and the Jury target share that bank. The collision case only admits owners
whose bank name already exists and checks that the rejected person factory
leaves the population, banks and assignments intact. The person factory calls
the same [financial-record path](financial-missions.md#financial-account-selection)
before the scene chooses the mission bank.
The console fixture verifies ordered computer queries in a replacement scene.

##### Jury issuance when the selected home is missing

A read-only replay of the pinned GOG Linux x86 executable queued Act 4
scene 8 for faction -1. `EventScheduler::Update` `0x08169ce0` left it
pending at equality and detached it one second later. The fixture supplied
an ordered person index and let the compiled selector filter it. It skipped
the nonzero-status character and the untargetable Player, then selected the
second eligible character with one scaled draw.
The compiled factory copied that name to `+0x19a` before looking up the
generated personal-computer name. The previous bank address at `+0x21a`
was still present at the lookup boundary.

With the home renamed, the compiled lookup returned null. The factory
issued the assertion diagnostic at source line 3644. The replay stopped at
the assertion's write to address zero at `0x081470ca`. It reached neither
the bank selector nor the in-game notice, assignment or scheduler calls.
Changing only the computer's name to the expected personal-computer name
reached the bank selector with mask 8 and the same one draw at entry.

Standalone deliberately ends this callback with one dated compatibility
notice. `campaign-startup-contract` checks the retained name and prior bank,
the absent bank draw, assignment and successor, and the saved outcome on
reopen. The original-game replay captures state at the assertion boundary.

<a id="arc-jury-reply"></a>
In Linux revision `1792877132011:57ded7a6:15`, `PlayerContactsARC`
`0x08151e90` checks faction -1 in Act 4, matches the objective 7
description after Darwin, and reads the resolution byte at `+0x198`.
`IsMissionComplete_SaveItForTheJury` `0x0814ed30` resolves the saved name
at `+0x19a`, the generated personal-computer name and the bank address
at `+0x21a`. A missing person uses the compatibility notice. The native
home and bank lookups assert on missing objects.

The claim scans visible bank logs by increasing physical slot. It tests for
type 2 and nonzero suspicion and calls `LogBank::TraceLog` `0x0811bd70` on
the source computer with skill 10, the bank as destination and the entry's
date. The first result equal to the personal computer address clears
suspicion in the bank entry and its present original. Target slots receive
no initial restoration. Relay banks still use the normal recovery rule,
including restoration when a trace fails. If no matching endpoint was
found, the Uplink news list qualifies on type 2 with the person's raw name
in data1 and the bank address in data2. A different nonempty trace endpoint
chooses different retry mail from a null result or absent connection.

Success sends mail, reduces Faith by 1.0 down to a 0.2 minimum, sets
the resolution byte, calls `PlayerCompletesSpecialMission(7)` and queues
`(4, 11)` in `RandomNumber(6) + 2` hours. There is no cutoff on the
incident or story's age. `Run_Act4Scene11` `0x08145ad0` publishes a
type-0 story about the technical director's arrest and queues nothing.

Linux `PlotGenerator::Save` and `Load` at `0x08144340` and
`0x081446f0` retain the name as a dynamic string. The macOS issue and
claim routines at `0x100128cd0` and `0x1001241e0` store and read the
same name at `+0x19e`. Ghidra revisions `1792877132011:57ded7a6:28`
and `1792887617858:2b0e7620:81`.

The [default reply](../content/mail.md#arcs-jury-reply) resolves the saved
name. The startup fixture reopens a conflicting ID and settles from the
captured name. It checks the ID-only fallback and an unknown name's notice
before scanning evidence. The campaign fixture also checks
a failed trace that restores relay evidence, both retry notices, exact news
fields, paired clearing on the first good trace and the bulletin after
reopening. The received outcome uses the existing checked mail publication.
Both log restoration and suspicion clearing flag their results for publication.
Relay restoration commits even when the claim produces retry mail.

##### Linux Jury arrest-story fallback

The pinned GOG Linux x86 replay entered `PlayerContactsARC` at `0x08151e90`
with one objective 7 assignment, an empty bank log and one staged Uplink
story. The compiled checker at `0x0814ed30` read the saved person's raw name
and the bank address. The adapters supplied the person, location, log and
news indexes and captured publication operations. One case supplied a type-0
story with the exact fields. Two type-2 cases changed only the person or only
the bank. All three sent the insufficient-evidence retry and retained the
assignment and Faith 0.7, with no award, draw or deadline.

The exact type-2 story was dated one day before the claim. It paid 20,000
credits with +10 Uplink and −10 Neuromancer, retired the assignment, marked
objective 7 and clamped Faith to 0.2. It left the bank log alone. One draw
queued scene 4/11 for 24 May 2010 at 11:00:20. A repeat claim kept the award
and deadline. A fresh process loaded the native plot and scheduler payloads,
retained the target, bank and settlement flags, and ran the compiled
scheduler at `0x08169ce0`. The event stayed queued at equality and published
one type-0 financial fraud bulletin at 11:00:21. The three retry payloads
reopened with no pending plot event.

The standalone [campaign startup check](../../tests/session_startup.cpp)
rejects the same three near-match fields in one archive, settles with the
older exact story and checks saved-name lookup, repeat claims and the
bulletin in its Jury fixtures. Its separate trace cases cover the bank and
relay log effects.

##### Jury evidence from a dial-up source

The Linux x86 claim at `0x0814ed30` resolves the source string through
`World::GetVLocation` and `VLocation::GetComputer`. It passes the owning
computer's log bank and address to `LogBank::TraceLog` at `0x0811bd70`,
with the bank's address as destination and skill 10. The trace follows each
later relay through the same location lookup. The macOS claim at
`0x1001241e0` uses the same source lookup before `0x1000eacc0`. Ghidra
revisions `1792877132011:0c9fe5fc:3` and `1792887617858:aebc3458:3`.

The campaign startup fixture stages a generated modem address in the bank's
log. The route marker is in the modem's owning computer. The queued reply
recovers that marker, clears the first qualifying bank entry and its
original, and pays the assignment. Reopening retains the evidence and the
single bulletin deadline. The bank log keeps the dialled source string.

###### Linux Jury dial-up claim and log reload

A read-only replay of the pinned GOG Linux x86 game entered
`PlayerContactsARC` at `0x08151e90` with an objective 7 assignment.
The bank held three suspicious entries in physical order: a type-1
entry and two type-2 entries with the same dial-up source. The fixture
resolved the dial-up location to its owning LAN computer. The compiled
trace used that computer's primary address, restored a deleted type-5
route there and followed it to the selected person's home.

Only the first matching type-2 bank row cleared in the visible and
original arrays. Both arrays ended with suspicion values 9, 0 and 9.
The dialled source stayed in both matching rows. The native settlement
requested 20,000 credits and score changes of +10 Uplink and −10
Neuromancer, removed the assignment and lowered Faith from 0.5 to 0.2.
It consumed one draw and scheduled scene 4/11 for 11:00:20 on 24 May 2010.
A duplicate reply produced no second settlement, draw or deadline.

A fresh headless process ran `LogBank::Load` at `0x0811b450` on both
banks written by `LogBank::Save` at `0x0811bbb0`. It recovered both
arrays with the same suspicion values, the dialled source and the
restored relay route. The separate plot and scheduler payloads retained
the objective, Faith and deadline. The bulletin stayed pending at
equality and published once at 11:00:21.

The replay supplies the staged locations, sparse arrays, settlement
publication and file I/O. The [standalone fixture](../../tests/session_startup.cpp)
checks the corresponding queued reply, payment and complete session
reopen with a generated modem address.

#### macOS Jury issue and settlement

Windowed macOS retail 1.6.9 at revision `1792887617858:2b0e7620:3`
loaded the [Act 4 Leader checkpoint](#macos-tracer-expiry-and-leader-handoff)
with ARC selected for the probe. The scheduler ran scene 8
(`0x100120d90`). The factory at `0x100128cd0` saved the selected person
and bank and issued the assignment at difficulty 10 for 20,000 credits,
with two links and no access code. Scene 3 was queued four days plus the
hour draw later.

The probe used synthetic evidence and invoked the ARC contact handler
(`0x1001233e0`). The objective 7 check (`0x1001241e0`) sent separate
retry notices for absent evidence and a trace ending at a different
person's home. Adding a type-2 story with the right person and wrong bank
still produced a retry. On one branch, adding the exact person and bank
story settled the assignment while leaving the mismatched trace's
visible and original suspicion at 2.

On a second branch reopened from the same unresolved save, two
suspicious type-2 entries traced to the selected home. Only the first
matching pair cleared. Both routes paid 20,000 credits, set objective 7,
reduced Faith and queued one scene 11 deadline. A repeat trace claim
kept the same award and deadline. The trace branch preserved the paired
suspicion values and its settlement through reload. The probe assigned
a valid in-game author to the fixture records for the next breach
check. The scheduler then dispatched the saved type-0 bulletin at
`0x100121240`.

##### Generated ARC Jury continuation

Read-only Ghidra checks on the pinned Linux x86 program confirmed the
route and settlement boundaries. `Agent::EstablishConnection` at
`0x080ffab0` connects through the chosen relays and disconnects before
resetting the route. The Jury checker at `0x0814ed30` drives
`LogBank::TraceLog` at `0x0811bd70` on a suspicious bank connection
and clears the matching visible and original suspicion when the trace
ends at the saved person's home.

The generated ARC test follows the paid Darwin save through the
scheduled Jury grant. The fixture invokes the shipped connection rule
for the assigned person, generating the bank entry and relay evidence
that the claim later traces. The
test saves and reopens the queued claim, then processes it through the
normal recipient update. It verifies the 20,000-credit award, objective
7, the paired suspicion clearing and the reduction in Faith. Another
reopen retains the bulletin, which runs after its deadline and keeps
Infiltration queued. The fixture advances directly to saved plot deadlines.

#### Paired Jury assignments

Linux `/Linux/uplink.bin.x86` revision `1792877132011:57ded7a6:28`
runs the ARC factory on each scene 8 dispatch at `0x0814a600`.
`GenerateMission_SaveItForTheJury` (`0x08146c60`) overwrites the
selected name and bank at `PlotGenerator+0x19a` and `+0x21a`. The
scene hands the assignment to the agent. The reply at `0x0814ed30` reads
those fields before calling `PlayerCompletesSpecialMission(this, 7)`.
The macOS `/macOS/Uplink` revision `1792887617858:2b0e7620:81` uses
the same sequence at `0x100120d90`, `0x100128cd0` and `0x1001241e0`,
with selection fields at `+0x19e` and `+0x21e`.

A windowed macOS retail 1.6.9 run started from the saved paired Darwin
deadlines, dispatched them and both ensuing Leader deadlines, then set
the faction to ARC for the two Jury deadlines. Each Jury dispatch preserved
the earlier assignment and added its own bank and home links, plus a scene 3
deadline four days and 0 to 11 drawn hours after dispatch. The two link
pairs differed and survived a save and reopen. The probe cleared the latest
bank's logs and staged type-2 arrest stories. The earlier person and bank
produced a retry. The latest pair paid 20,000 credits, removed the first
assignment, reduced Faith and queued one scene 11 bulletin. Both scene 3
deadlines remained. Repeating the claim after reopening preserved the
second assignment, award and bulletin. The window measured 923 × 717
on a 1792 × 1120 display.

The base `world.plot-scene` provider appends through
`assign_repeatable_special_person_at`. The existing `world.plot-reply`
provider reads the latest campaign fields and settles the first match.

<a id="arc-infiltration-assignment"></a>
In Linux revision `1792877132011:57ded7a6:15`, `Run_Act4Scene3`
`0x0814aa20` calls `GenerateMission_ARCInfiltration` `0x08147ce0`.
The factory resolves the generated ARC LAN name from
`NameGenerator::GenerateLANName` `0x0813f6e0`, then the existing Arunmor
File Server. An absent site produces a compatibility notice in the factory
and another in the caller. Before placing data, it draws four
`RandomNumber(26)` letters and uses them in reverse order for the `temp`
login suffix. It inserts the `infiltrate` account with security 3 through
the File Server's record bank without checking whether the computer runs.

The ARC LAN bank receives nine `ARC-REVELATION <index>.dat` entries with
indices 0 through 8 and details `(1, 10, 5, 0, 1.0, 0)`. The factory tries
placement and grows by the incoming file's size on a miss before calling
`DataBank::PutData` `0x08112540`. Objective 3 uses mission type 0,
difficulty 10, payments 30,000 and 33,000 and ranks 10 and 99. The mission grants
the LAN and File Server links and the temporary File Server code. Only faction
+1 receives the direct assignment. The other path posts the offer and schedules
`(4, 15)` after seven days plus `RandomNumber(2)` hours. Both successful paths
queue `(4, 9)` after four days plus `RandomNumber(5)` hours.

The [scene provider](../content/sessions.md#arunmors-revelation-research-assignment)
uses the shared checked deposit and credentialed assignment hosts. Campaign
startup verifies the faction split, offline account insertion, full-bank growth
and reopening. The replacement console fixture verifies offline account insertion
through the version-40 host.

The [retail Act 4 trace](#macos-unaligned-act-4-handoff) verified the
[macOS suffix order](#campaign-delivery-selection-draws) and all nine
placements.

In revision `1792877132011:57ded7a6:28`, `GenerateMainServer` `0x08127f30`
adds the Files page to the same LAN computer that holds the deposited
research. `FileServerScreenInterface::FileClick` `0x0809af70` passes the
selected bank and memory index to the targeted task. `FileCopier::SetTarget`
`0x080c1be0` clones the file into a valid destination. The research reply
later checks the delivery bank and counts readable files.

The [LAN main-server journey](../../tests/mainframe_access.cpp) issues the
default scene against a synthetic captured LAN and a generated Arunmor File
Server. It authenticates at the LAN main server, downloads three fragments
into gateway memory and uses Decrypter on the local copies. It uses the
assignment's login to upload the copies through the delivery bank's free-space
row. The checked mail send and world update settle 30 Gq for 30,000 credits
and a one-point Faith increase. The paid state is verified on reopen.

#### Leader and Infiltration when a delivery site is missing

Read-only replays in the pinned GOG Linux x86 executable queued Leader
(Act 4 scene 2) or Infiltration (Act 4 scene 3) with a later event still
pending. For each scene the fixture removed either the target or the existing
Arunmor File Server and ran all three factions. `EventScheduler::Update`
`0x08169ce0` left the queue unchanged at the issuance deadline and
dispatched only the issuance event one second later. With the target absent,
the compiled factory performed only the target lookup. When the File Server
was absent, it resolved the target first and then tried the File Server.

| Scene | Missing site | Factory diagnostic line | Scene diagnostic line |
| --- | --- | ---: | ---: |
| Leader | Arunmor Internal Services | 3138 | 2121 |
| Leader | Arunmor File Server | 3146 | 2121 |
| Infiltration | ARC LAN | 3244 | 2167 |
| Infiltration | Arunmor File Server | 3252 | 2167 |

Every case sent the two notices to the Player with the dispatch date. The
compiled callbacks made no RNG draw, deposit, account insertion, grant,
direct assignment, board publication or follow-up. The later event kept its
deadline. Native `Message::Save` and `Message::Load` retained the two envelopes,
distinct bodies and dates in order through an in-memory file adapter.

The standalone `campaign-startup-contract` checks both missing dependencies
for each scene in a generated world. Separate saved profiles reopen the two
notices, the later deadlines and the existing files, accounts and grants.
The standalone English catalog uses the same compatibility body for both
notices.

#### Repeated Leader and Infiltration offers

Linux Act 4 scene 2 at `0x0814ac80` calls the Leader factory at
`0x08148520`. Scene 3 at `0x0814aa20` calls the Infiltration factory at
`0x08147ce0`. Both dispatches create their mission before branching on
faction. The board branch uses `CompanyUplink::CreateMission` at
`0x08103920`. Expiry handlers at `0x08146120` and `0x08146010` remove
the first matching offer per dispatch, raise Faith by 1.0 and 2.0
respectively and queue separate bulletins. The macOS scene entries are
`0x100120560` and `0x100120790`, with factories at `0x100127320` and
`0x100127bc0`. Revisions `1792877132011:57ded7a6:28` and
`1792887617858:2b0e7620:81`.

A windowed macOS 1.6.9 probe resumed the
[tied Tracer board save](#tied-tracer-offers-and-expiry) and dispatched
the queued unaligned campaign events. Both Darwin deadlines led to
Leader offers with distinct accounts and matching briefing credentials.
The File Server gained two Revelation copies. Both Jury deadlines led to
Infiltration offers with distinct accounts. The ARC LAN gained two copies
of each of the nine encrypted fragments. Each issue pair kept its two
successor and two expiry deadlines through native reopen. Both expiry
pairs removed offers in board order and raised Faith once per removal.

The base `world.plot-scene` rules use the repeatable credentialed host
and attach terms by mission ID. Campaign startup checks both repeated
issues, including the separate credentials, file deposits, deadlines
and first expiry after a record round trip. The replacement provider
checks distinct Contact terms and saved credential arguments on the two
direct assignments.

<a id="arc-infiltration-reply"></a>
In Linux revision `1792877132011:57ded7a6:15`, `PlayerContactsARUNMOR`
`0x08151950` checks the objective 3 description during Act 4 after
objectives 1 and 2. It checks the resolution byte at `+0x196`. There is
no faction guard. `IsMissionComplete_ARCInfiltration` `0x0814fa60`
resolves the Arunmor File Server and scans the bank's visible file entries
in physical order. It counts the stored size of the first unencrypted
file with `REVELATION` in its title for each parsed index from 0 through
9. Missing infrastructure produces a compatibility notice and a zero
total produces the retry.

The success notice gives the counted total and player name before
`PlayerCompletesSpecialMission(3)`. At `0x0814fd81..0x0814fdbf`, the
x87 instructions load the integer total, divide by 90 and multiply by
3. The control-word change at `0x0814fda4` selects truncation for
`FISTP`. The result adds that many levels to Faith. Settlement uses the
active assignment's full saved payment and difficulty, then queues
`(4, 6)` in `RandomNumber(6) + 2` hours.

`Run_Act4Scene15` `0x08146010` only sets the resolution byte, adds 2.0
to Faith and queues `(4, 6)` after `RandomNumber(6)` hours if the board
removal succeeded. The dispatcher sets the phase even when no offer was
removed. `Run_Act4Scene6` `0x08145c50` publishes the ARC mainframe
story with default news type 0 and no successor.

The [default reply](../content/mail.md#revelation-research-delivery-reply)
reuses the existing file-bank reads, extended arithmetic, settlement and
notice mechanisms. Campaign startup verifies the scoring boundaries, sparse
deliveries, notice order, unaccepted and accepted expiry, and bulletin
publication after reopening.

#### macOS Infiltration issue and settlement

A windowed macOS 1.6.9 probe at revision `1792887617858:2b0e7620:3`
continued from the [settled Leader checkpoint](#macos-leader-issue-and-settlement).
The scheduler retained scene 3 at its exact deadline. One second later,
`0x100120790` issued the direct assignment. The factory at `0x100127bc0`
added one account to Arunmor's File Server and left its data intact. Native
reload retained the nine encrypted 10 Gq fragments in the ARC LAN, the
two mission links, the single File Server code and the matching briefing
login. The direct assignment queued scene 9 and left no scene 15 deadline.

The debugger cloned issued fragments into the delivery bank, staged their
size and encryption fields for each case, and submitted a matching reply
body to `0x100124ca0`. The objective check at `0x100125570` sent a retry
for an encrypted-only delivery. In a separate case it counted 29 Gq
from the first readable index-zero entry and skipped a later duplicate
and an index-ten entry. Another delivery counted 30 Gq from indices
zero, one and nine in the bank. Each positive result paid 30,000 once,
added 10 to both raw ratings, and left the delivery bank intact. Faith
gained zero and one respectively. Both confirmations reported the useful
size and preceded the promotion notice. Each settlement set the objective
and resolution flags and queued scene 6.

Reopening the 30 Gq settlement retained the bank, payment, and both saved
deadlines. At the exact deadline, scene 6 stayed queued.
`0x100120ae0` published one type-0 mainframe bulletin one second later.

The generated-first-save campaign check carries the earned Arunmor
faction through Leader and Infiltration after Tracer. It follows the
saved scene deadlines through the alternate Darwin, Jury and ShinyHammer
outcomes. Leader's File Server grant authenticates after reopening and
File Copier downloads its issued Revelation 1.0. The queued reply pays
with the naturally clean target. The test checks all nine issued research
fragments and stages three readable copies in the delivery bank for
Infiltration. Both claims survive reopening and pay once, increasing Faith
and preserving their parallel deadlines. The playable save reaches the
Act 5 warning with objectives 0–3 complete and the launch queued. The
[LAN journey](#arc-infiltration-assignment) checks the separate access and
decryption steps.

#### Infiltration claim before board acceptance

A separate macOS 1.6.9 probe set the faction to unaligned in a private
Act 4 save and dispatched the scheduled scenes through the Infiltration
offer at `0x100120790`. The debugger copied three readable 10 Gq fragments
to Arunmor's File Server and submitted the matching reply through
`0x100124ca0`. The checker at `0x100125570` sent one confirmation, raised
Faith by 1.0, set the resolution byte and queued scene 6. The board offer,
its expiry, the delivery bank, the balance and both ratings stayed as
saved. Objective 3 remained incomplete. Repeating the reply had no effect.

The offer and both deadlines survived reload. After the first bulletin,
the scheduler kept the offer at the exact expiry date. One second later
`0x100121580` removed the offer through `0x1001230f0`, added 2.0 to the
current Faith version and queued scene 6 again. The expiry checks for
board removal independently of the resolution byte. Linux `0x08146010`
has the same gate. Reopening retained the second deadline and the Faith
increase with objective 3 still incomplete. Ghidra revisions
`1792887617858:2b0e7620:81` and `1792877132011:57ded7a6:28`. The macOS
probe ran in a 923 × 717 window and used debugger-driven mail and timing.

`campaign-startup-contract` checks the bundled reply against a reopened
board offer with a synthetic 30 Gq delivery. It checks the confirmation,
unchanged award state, the exact bulletin draw and a repeated claim.
The expiry check reopens that resolved offer and isolates scene 15 to
verify removal, the second Faith gain and the new bulletin deadline.

##### Linux Infiltration reply before acceptance

The pinned GOG Linux x86 executable (`/Linux/uplink.bin.x86`, SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`,
Ghidra revision `1792877132011:0c9fe5fc:15`) ran
`PlayerContactsARUNMOR` (`0x08151950`) with the native objective 3
description in the reply. The probe set Act 4 scene 3 and modelled an
empty active assignment list. The native checker (`0x0814fa60`) read
the staged File Server bank through the stock DataBank routines.
The harness supplied world lookups, inbox and scheduler storage, and
runtime library calls.

An encrypted-only bank produced one retry and no draw or deadline.
With readable copies, the checker counted 30 Gq at indices 0, 1 and 9.
The bank included empty slots, an encrypted first copy of index 0, a later
readable duplicate of index 0 and an out-of-range index 10. The confirmation
reported the useful size. Faith rose from 2.0 to 3.0 and the resolution
byte was set. The native settlement scan (`0x0814e6d0`) found no assignment,
so it left the completed-objective mask and award state unchanged. At the
held date of 2010-05-24 16:00:20, one shared draw queued scene 4/6 at
18:00:20. The delivery bank was unchanged. Repeating the reply returned
without another bank lookup, notice or draw.

The bundled rule reproduced both outcomes from copies of the saved
Infiltration board offer. The comparison used the standalone catalog's
retry and confirmation entries and checked the confirmation's 30 Gq
argument. Fresh standalone processes reopened the prepared saves with
the bank, offer and expiry intact. The Linux probe stopped at the mail
handler and scheduler insertion boundary.

##### Research report and board expiry in one sweep

Linux `World::Update` at `0x081702f0` visits recipient mail before
the scheduler. In revision `1792877132011:0c9fe5fc:3`, the Infiltration
claim at `0x0814fa60` sets the resolution byte, and expiry at
`0x08146010` checks the board independently. The macOS claim and expiry
at `0x100125570` and `0x100121580` both write the resolution byte at
plot offset `0x19a`. The expiry adds its own Faith gain only when it
removes an offer. Ghidra macOS revision `1792887617858:aebc3458:3`.

A windowed macOS 1.6.9 run reopened a queued 30 Gq report and a staged
expiry. The scheduler kept the expiry at equality. One second later,
the debugger called the recipient and scheduler in world-update order.
The reply raised Faith from 2.0 to 3.0, sent one confirmation and drew
a bulletin deadline two hours ahead. Expiry took Faith to 5.0 and drew
another bulletin for the current date. Both deadlines stayed queued
and survived reopening. Balance, scores and the completion mask were
unchanged.

A second windowed run staged the due expiry after the direct assignment
route. The reply credited 30,000, raised both scores by 10, set objective
3 and moved Faith from 2.0 to 3.0. There was no board offer to remove.
Expiry consumed its deadline without a draw and the reply's single
bulletin survived reopening.

`campaign-startup-contract` reopens the queued report at the saved
expiry date and admits the next world update with both callbacks.
It compares the exact successor dates and insertion order from the
two draws. With an offer still on the board, both Faith gains apply
and no payment is due. With the mission already accepted, the reply
settles it and expiry has no second gain or draw. Both branches retain
their state and queue across another reopen.

<a id="shiny-hammer-assignment"></a>
In Linux revision `1792877132011:57ded7a6:15`, `Run_Act4Scene9`
`0x0814a3e0` sends faction -1 to `GenerateMission_ShinyHammer`
`0x08146930`. The factory derives Arunmor's LAN name and resolves the
existing computer. A missing LAN emits a compatibility notice in the
factory and another in the caller before the caller returns.

The factory uses the first four bytes of the raw owner at computer
`+0x54` for ten `-FAITH <index>.dat` entries, 0 through 9. It draws
`RandomNumber(10) + 1` for size and then `RandomNumber(5)` for encryption.
Each entry has type 1, compression zero, version 1.0 and software type
zero. A placement miss grows the bank by the file's size before insertion.
The factory creates a type-0 mission with description slot 8, difficulty
15 and a 30,000-credit payment with no second term. It gives no links
or codes. The scene assigns it directly to the Player.

Other factions set the resolution byte at `+0x199` and reduce Faith by
1.0 with a 0.2 minimum. That branch queues `(4, 12)` after
`RandomNumber(3)` hours. Both successful paths queue `(5, 1)` after
ten days and `RandomNumber(12)` hours.

The [default scene](../content/sessions.md#shinyhammer-assignment) uses
the existing deposit and direct-assignment hosts. The campaign fixture
checks exact file draws, retention of existing contents, both faction
outcomes and reopening. The paid [claim check](#campaign-disruption-objective)
uses the file bank on the generated Arunmor LAN.

#### ShinyHammer issuance without the Arunmor LAN

A read-only replay of the pinned GOG Linux x86 executable queued scene 4/9
for each faction with the canonical Arunmor LAN name absent. The compiled
scheduler at `0x08169ce0` held the scene at equality and dispatched it one
second later. A later event kept its deadline and stayed ahead of the new
events in the two branches that scheduled them.

The ARC branch tried the LAN lookup once and delivered two notices dated
at dispatch. The factory and scene bodies identified source lines 3705 and
2374, respectively. It left Faith at 2.5 and the resolution byte clear. The
callback made no draw, file deposit, mission assignment, or successor.
Native message serialization retained both notices in order.

Neutral and Arunmor branches skipped the LAN lookup and set the resolution
byte at `+0x199`. Faith moved from 0.5 to 0.2 and 2.5 to 1.5, respectively.
Neither sent mail. The two supplied samples produced scaled results of one
for R(3) and six for R(12). From the dispatch date of 2010-03-24 12:30:01,
both queued scene 4/12 at 13:30:01 and scene 5/1 at 2010-04-04 18:30:01.
The warning deadline crosses a 30-day game month. The compiled plot and scheduler
codecs retained the phase, resolution, Faith and all three ordered events
through an in-memory file adapter.

`campaign-startup-contract` exercises the missing named site under all three
factions. It checks draw consumption, notices, grants and saved deadlines
before reopening each outcome from a separate standalone profile.

<a id="revelation-launch-warning"></a>
In Linux revision `1792877132011:57ded7a6:15`, `Run_Act5Scene1`
`0x08145e90` constructs a default type-0 article about speculation
over Revelation and publishes it through `CompanyUplink::CreateNews`
`0x08103730`. It then copies the current world date, adds scaled
`RandomNumber(6)` hours at `0x08145f30` and inserts `(5, 2)` into the event
scheduler. It reads no faction or program version.

The [default scene](../content/sessions.md#revelation-launch-warning)
uses the existing phase, news and deadline hosts. The campaign fixture
checks the zero-hour and five-hour draws, the strict dispatch boundary,
the dated article and the saved successor after reopening.

#### macOS unaligned Act 4 handoff

A windowed macOS 1.6.9 probe loaded the
[Leader checkpoint](#macos-tracer-expiry-and-leader-handoff) and advanced
the clock to one second after each saved deadline. The Jury scene
`0x100120d90` lowered Faith. Its bulletin preceded Leader expiry at
`0x100121470`. Expiry removed the board offer, added 1.0 to Faith and
queued the arrest bulletin before Infiltration.

Infiltration at `0x100120790` installed a third account on the Arunmor
File Server and placed all nine encrypted research fragments on the ARC
LAN. From the first placement to the ninth, the bank grew from 97 to 137
units in four ten-unit steps.
ShinyHammer at `0x100120f80` lowered Faith again and queued its bulletin
and Act 5 scene 1. Infiltration expired at `0x100121580`, removed its offer,
added 2.0 to Faith and queued its bulletin ahead of the launch warning.

The warning at `0x100121690` published one bulletin and queued the
launch. Native reload retained the nine fragments, four resolution
bytes, Revelation 3.0, Faith 2.2 and the exact launch deadline.
The bundled Lua replay matched the versions, board changes and nine
successor dates across ten scenes using the captured hour draws and test
hosts. It checked the Infiltration account suffix in the Linux order.

<a id="revelation-launch"></a>
In Linux revision `1792877132011:57ded7a6:15`, `Run_Act5Scene2`
`0x0814d700` calls `PlayerFailsSpecialMission` `0x08146510` for
1, 2, 3, 6, 7 and 8 in that order. Each call removes the first matching
assignment without settlement. The scene then branches on the faction field.
An unaligned Player gets only `(5, 4)` after `RandomNumber(2)` hours.

ARC sends `Revelation_Tracker` v1.0 and `Revelation` at the saved
Revelation version as two consecutive attachments. Both have native
file details `(2, 3, 0, 0, version, 10)`. Each send queues the mail and
tries first-fit placement independently before the next send. In Linux
revision `1792877132011:57ded7a6:28`, `Player::GiveMessage` at
`0x081661d0` ignores the result of `DataBank::PutData` at `0x08112540`.
With room for just one file, the tracker takes the space and the payload
stays attached to its message. The GrandTour factory at
`0x08146620` names the Player in the briefing and gives objective 9
with difficulty 20 and 50,000 credits. It grants no link or code.
The scene sets speed 1, queues `(5, 5)` after
`truncate(3 - (Faith - Revelation))` minutes, and independently queues
`(5, 6)` after 15 minutes.

The macOS 1.6.9 program `/macOS/Uplink` at revision
`1792887617858:2b0e7620:3` sends the same attachments in the same order
from `0x1001217e0`. The sender at `0x10013b8d0` dispatches through
vtable offset `+0x40`. The Player implementation at `0x10013dfd0`
queues the message, copies the attachment and ignores the first-fit
result from `0x1000dfe60`.

The CounterAttack factory at `0x08147850` formats the existing Arunmor
File Server and attempts to place the tracker and Faith at the saved
version. It ignores placement failure. `DataBank::Format` sets the
pending flag at bank `+0x24`. The four `RandomNumber(26)` draws for the
`temp` suffix are reversed. The new `faithinchaos` account has security
3. The factory grants the File Server link and code to objective 4 at
difficulty 20 and 50,000 credits. Missing infrastructure produces a
notice in the factory and another in the caller.

After giving CounterAttack and setting speed 1, the scene calls
`GetRandomComputer(6)` and `RunRevelation` `0x0814d5d0` three times.
The latter skips a positive infection version. For a clean target,
`InfectWithRevelation` `0x08109d00` stores the version and date. Versions
up to 1.0 also stop the computer, format its file bank, empty its logs
and publish the type-6 story through `NewsRevelationUsed` `0x08145370`.
The three calls do not increment the Player attempt counter.
The final deadlines are `(5, 5)` after
`truncate(3 - (Revelation - Faith))` minutes and `(5, 6)` after 10
minutes. The x87 conversions at `0x0814d93f` and `0x0814dcc7` truncate.
`Date::AdvanceMinute` `0x081212d0` supports negative offsets.

The macOS scene computes the first interval in binary32 with `SUBSS`
and `ADDSS`, then truncates with `CVTTSS2SI` at `0x100121a4c` and
`0x100121c7e`. With stored Revelation 2.1f and Faith 0.1f, the ARC
branch calculates four minutes on the Linux x87 path and five on macOS.
The standalone uses the Linux arithmetic for this deadline.

The [selected scene](../content/sessions.md#revelation-launch) composes
existing mail, account, transmission and clock mechanisms. Campaign startup
checks all factions, objective retirement, signed deadlines, both infection
effect branches, repeated targets, mail order, speed and saved reopening.
The ARC handoff check exercises a full gateway, a free 3 Gq run and a free
6 Gq run. Both messages and the assignment survive failed
file placement, and their successor deadlines keep the same order.
The replacement console fixture exercises the version-41 speed and offline
equipment operations. The [Revelation Tracker](#tracker-entries-after-inquiry-closure)
opens the delivered executable through Software.

#### Windows CounterAttack handoff and outbreak deadlines

In the [pinned Windows x86 build](#stock-creation-and-profile-loading),
the launch handler at `0x004a49c0` retires objectives 1, 2, 3, 6, 7
and 8 before the faction check. The CounterAttack factory at
`0x004a0d80` formats the existing delivery bank, then attempts to place
Revelation Tracker and Faith. It continues after both placement calls.
The four bound-26 calls at `0x004a0ee4..0x004a0f0e` push their letters
onto the stack in draw order. The formatter therefore uses the fourth
draw first, matching Linux x86. A missing server returns before the
launch sets speed or schedules the outbreak. A successful launch gives
the assignment, sets speed 1 and makes three attempts to infect a target.

The Windows first interval uses x87 subtraction at `0x004a4c62` for
ARC and `0x004a4eb9` for Arunmor, then passes the signed integer to
`Date::AdvanceMinute`. Both branches take a fresh world date for the
separate ending, at 15 or 10 minutes respectively. During recurrence,
`0x0049cec0` enforces a one-minute minimum. Scene 6 sets the stop
and recovery bytes at `0x00499547` and `0x0049954d`. The next repeat
consumes the stop byte by clearing it and returning before it queues
a successor.

A host-side arithmetic replay found the same first intervals on the
Windows 53-bit and Linux x86 extended paths for the cases below. With
Revelation 1.0 and Faith 4.0 or 5.0 on the ARC path, the first interval
is zero or minus one minute. Given the Windows two-pass scheduler,
an equal deadline stays queued and an overdue deadline can run on
pass two. This comparison uses static disassembly and a scheduling
replay.

#### Zero and overdue outbreak deadlines at launch

In the pinned Linux x86 program, `Run_Act5Scene2` at `0x0814d700`
passes the signed first interval to `Date::AdvanceMinute`
(`0x081212d0`). `Run_Act5Scene5` at `0x0814e160` clamps its repeat
to at least one minute. `EventScheduler::Update` at `0x08169ce0`
allows a second pass when the first callback changed the pending
count. Event equality is still held. Ghidra revision
`1792877132011:0c9fe5fc:3`.

A windowed macOS 1.6.9 replay staged ARC alignment, Revelation 1.0
and one tracked offline computer. Faith 4.0 made the first interval
zero, and Faith 5.0 made it minus one minute. Both launch events
held at equality and appended one GrandTour assignment on dispatch.
At noon, the one-pass scheduler at `0x1001427f0` retained the new
outbreak at noon or 11:59, respectively, and queued the independent
12:15 ending.

After saving and reopening the launch, an additional scheduler pass
at noon kept the equal event pending and ran the overdue one. Advancing
one second made the equal event due. Both outbreak callbacks cleared
the sole tracked infection with one selection draw, retained the
assignment and ending, and queued a repeat one minute after cleanup.
The final queues survived reopening. The probe called the stock
macOS scheduler separately for each pass.

The standalone `campaign-startup-contract` checks both cases
through the live world command. Its Linux-style second pass runs the
overdue cleanup in the same update as the launch. The equal event
survives a reload and runs on the next admitted world tick, three
seconds later. The regression checks the saved phase, draw count,
event identities, single assignment and independent ending deadline.

<a id="recurring-revelation-outbreak"></a>
`PlotGenerator::Run_Act5Scene5` `0x0814e160` at Linux revision
`1792877132011:57ded7a6:15` clears byte `+0x26d` and returns when it is
set. Otherwise faction +1 draws `GetRandomComputer(6)` once and calls the
direct Revelation overload `0x0814d5d0` with exposure 2. That overload
skips positive infections without redrawing and does not increment the
attempt counter for this caller.

For faction -1, the scene draws `RandomNumber(size)` only when the tracked
infection list at `+0x258` is nonempty. It passes that entry and the saved
Faith version to `RunFaith` `0x0814e030`. The disinfection routine at
`0x08109d90` accepts stopped computers and notifies the plot before zeroing
the version. This path uses the same version check and probability draw
as the console program.

Both sides repeat scene 5. The x87 conversions at `0x0814e20f` and
`0x0814e32b` truncate `3 - (active version - opposing version)` toward
zero. The next instructions clamp to one minute before advancing the date.
Other faction values return without any successor. Scene 6 writes the byte
at `+0x26d`; the base scene sets the equivalent pack-owned flag.

The [base recurrence](../content/sessions.md#recurring-revelation-outbreak)
reuses the direct launch and selected Faith rule. The campaign fixture
checks the seeded Arunmor branch, including a selected positive target.
The console fixture checks the ARC branch with and without tracked targets,
probability draws, a skipped tick, an unaligned tick, and a replacement
Faith provider.

#### Recurring outbreak intervals near a whole minute

The macOS repeat handler at `0x1001221d0` subtracts the active version
from the opposing version in binary32, then adds 3.0 in binary32. The
conversions at `0x100122256` and `0x1001224a9` truncate the Arunmor and
ARC intervals respectively. Both enforce a one-minute minimum.
Linux x86 conversions at `0x0814e32b` and `0x0814e20f` use
extended precision until truncation. Windows uses 53-bit x87
arithmetic at `0x0049cf61` and `0x0049d092`. Linux x86-64 uses
binary32 subtraction before the launch conversions at `0x004e7fd2`
and `0x004e82cf` and the repeat conversions at `0x004e879c` and
`0x004e888f`. The replay gives these repeat intervals.

| Faction | Stored Revelation | Stored Faith | Linux x86 and Windows | Linux x86-64 and macOS |
| --- | --- | --- | ---: | ---: |
| ARC | `2.1f` | `0.1f` | 4 min | 5 min |
| Arunmor | `1.5f` | `0x3effffff`, the binary32 predecessor of 0.5 | 1 min | 2 min |

For ARC the first pair is the same one used in the launch comparison.
For Arunmor the unrounded interval is just below two minutes. The
macOS subtraction rounds the version difference to minus one before
the addition. The same dispatch time therefore yields different
repeat deadlines.

Eight local Lua checks drove the bundled scene with test hosts. Both
version pairs schedule the Linux x86 interval and use the correct
faction action. The checks also cover the one-minute clamp for zero
and negative intervals, an unaligned tick that exits, the ARC defeat,
and the raid's stop flag taking effect once on the next pending tick.
The checks cover scene scheduling and host call order.

#### macOS ARC outbreak with tracked infections

A windowed macOS 1.6.9 probe reopened the Act 5 warning checkpoint on
Ghidra revision `1792887617858:2b0e7620:3`. It staged the ARC faction,
dispatched the saved launch deadline and added two tracked infections
through the native direct-launch routine at `0x100125d50`. Their
versions were 3.0 and 2.0, with campaign Faith at binary32 2.2.
Scene 5 stayed queued at the exact deadline. At deadline plus one
second, the native scheduler entered the scene at `0x1001221d0`.

The first two ticks each drew from two tracked infections and selected
the 3.0 target. Faith at `0x100125e00` drew below 100. A result of 61
left both infections active. A result of 60 cleared the selected target
and removed it from the list. The probe stopped the remaining 2.0
target at the third scene's entry, after the other due callbacks.
That tick drew once from the singleton list, made no probability
draw and cleared the infection without restarting the computer.

Each tick scheduled its successor three minutes after dispatch and
preserved the independent defeat deadline. Reload retained the empty
infection list, both computers' resulting states, phase `(5, 5)` and
both deadlines. A replay through test hosts supplied the five recorded
draw results to the bundled scene and Faith exports. It matched the
three transitions and successor dates. The forced seeds and stopped
flag isolate these branches in the private retail checkpoint.

A second windowed probe checked range scaling in macOS revision
`1792887617858:aebc3458:3`. It seeded LibSystem's generator and dispatched
the native scene from a private checkpoint with the same infection and Faith
versions. The first draw at seed 35 was 588245. Scaling selected the first
site even though the value was odd. The second draw was 1296699127 and the
scaled roll of 60 cleared that site. At seed 324 the first site stayed
infected on a scaled roll of 61.

`console-page-contract` replays three transitions through the standalone
world scheduler with portable seed 40578. The first site draw scales to
index zero and the next draw scales to 61. The second tick selects the
same site with a roll of 60. Both fixture targets stay stopped to isolate
the scene's draws from computer activity. Each tick stays queued at deadline
equality, then runs one second later. The saves retain the ordered infection
list, the consumed RNG state, the three-minute successor and the independent
defeat deadline through every reopen.

<a id="revelation-aftermath"></a>
In Linux revision `1792877132011:57ded7a6:15`, `Run_Act5Scene3`
`0x081495d0` publishes the containment story and `Run_Act5Scene4`
`0x08149440` publishes the widespread-damage story. Each constructs a
type-0 article and calls `CompanyUplink::CreateNews` `0x08103730` before
adding two days and scaled `RandomNumber(12)` hours to the current date. The
calls are at `0x08149680` and `0x081494f0`, respectively.
Both queue `(6, 1)`. The dispatcher sets the corresponding phase.
These scene bodies do not read or change infections, factions or rewards.

The unaligned branch of `Run_Act5Scene2` `0x0814d700` schedules scene 4 after
scaled `RandomNumber(2)` hours at `0x0814d7b2`.
The native containment deadline comes from `Disinfected` `0x0814e8a0`
after it removes the last infection with the endgame gate set and the
Player allied with Arunmor. If objective 4 was still incomplete, that
callback pays it, records the win and queues scene 3 three hours later.
Those effects belong to the recovery rule.

The [base scenes](../content/sessions.md#revelation-aftermath) use the
existing phase, news and queue operations. The campaign check reopens
the unaligned launch's deadline and a supplied containment deadline.
It checks strict admission, the two dated articles and their saved
Act 6 successors. The [CounterAttack journey](#campaign-recovery-reward)
also reaches scene 3 through real program cleanup.

<a id="revelation-investigation-reports"></a>
The pinned Linux x86 program at revision `1792877132011:57ded7a6:15`
contains `PlotGenerator::Run_Act6Scene1` at `0x081492b0`,
`Run_Act6Scene2` at `0x08149120` and `Run_Act6Scene3` at
`0x08145950`. Each constructs a type-0 article and publishes it through
`CompanyUplink::CreateNews` `0x08103730`. The articles cover Andromeda's
leader issuing a statement through counsel, the two defendants'
convictions and sentences, and the network's survival after the outbreak. The last article
also reports ARC's closure and Faith's commercial release.

The scene 1 and scene 2 bodies publish before advancing the current date
by seven and four days respectively. Each draws scaled `RandomNumber(12)` once
for the added hours at `0x08149360` and `0x081491d0` and queues the following scene. Scene 3 ends after
publication. The dispatcher records each phase. The bodies run for all
factions and leave infections, awards and ending state alone.

The [base rule](../content/sessions.md#revelation-investigation-reports)
uses the existing phase, news and queue operations and the English
`plot.revelation-investigation.*` captions. The campaign fixture follows
both aftermath reports into Act 6. It checks the strict deadline, article,
phase, exact RNG state and queue across a save/reopen after every report.
The console fixture follows the unaligned launch's saved deadline through
the damage report and all three Act 6 articles using world updates. It
advances the clock to each deadline and reopens between reports. The last
report leaves the session playable with no further campaign scene queued.

#### macOS unaligned launch and aftermath

A windowed macOS 1.6.9 run loaded the
[saved launch deadline](#macos-unaligned-act-4-handoff). The test gave
the Player one Leader assignment through the native factory and grant
routine. For each of the five remaining scenes, the debugger ran the
scheduler at the exact deadline and again one second later. The
equal-date pass kept the phase and deadline. The later pass dispatched
the scene.

Act 5 scene 2 at `0x1001217e0` called the expiry routine in order for
objectives 1, 2, 3, 6, 7 and 8. It removed the seeded Leader assignment
and kept the existing ordinary assignment. The unaligned branch queued
scene 4 with one draw of zero or one hour. It sent no campaign mail.

Scene 4 at `0x100122070` and Act 6 scenes 1–3 at `0x1001226c0`,
`0x100122820` and `0x100122980` each published a type-0 bulletin.
The final scene left the campaign queue empty. Native reload retained
phase `(6, 3)`, the program versions, one recorded launch attempt,
the empty infection list and the ordinary assignment. The bundled
Lua replay matched the expiry calls, four bulletin operations and
four successor dates on the captured inputs through test hosts.

The generated-first-save campaign test takes the unaligned Act 2 launch
after closing the inquiry home. It follows the saved deadlines, ignores
the Tracer, Leader and Infiltration offers, and verifies their board
expiries. The resulting warning preserves Revelation 3.0 and Faith 2.2.
The launch issues no new mail or assignment and queues the damage
report. Reopening after the damage report, statement, verdict and
retrospective retains one launch attempt, the existing tracked-infection
state, the original awards and the ordinary assignments. The scheduler
has no campaign scene left after Act 6. The test advances to saved
campaign deadlines with ordinary recurring events parked.

##### Outbreak aftermath across four builds

The pinned Windows x86, Linux x86 and Linux x86-64 handlers publish
one bulletin through Uplink before drawing the successor hour.
The contained and outbreak branches converge on the same Act 6
sequence. Earlier windowed macOS runs cover the outbreak route
above and the [contained route](#macos-counterattack-handoff-and-recovery).

| Scene | Bulletin | Windows x86 | Linux x86 | Linux x86-64 | Successor |
| --- | --- | --- | --- | --- | --- |
| 5.3 | Containment | `0x00499220` | `0x081495d0` | `0x004e4260` | 6.1 after two days plus 0–11 hours |
| 5.4 | Outbreak | `0x004993a0` | `0x08149440` | `0x004e4100` | 6.1 after two days plus 0–11 hours |
| 6.1 | Statement | `0x00499600` | `0x081492b0` | `0x004e3fa0` | 6.2 after seven days plus 0–11 hours |
| 6.2 | Verdict | `0x00499780` | `0x08149120` | `0x004e3e40` | 6.3 after four days plus 0–11 hours |
| 6.3 | Retrospective | `0x00499900` | `0x08145950` | `0x004e0e70` | None |

Windows advances a copy of the dispatch date by the fixed day count
at `0x004240f0`. Its bounded draw at `0x0048cb70` scales the 15-bit
CRT sample by 12 divided by 32,767, truncates and caps at 11. A replay
of all 32,768 possible samples verified the hour range. The last scene
publishes without making a draw or scheduling an event. These Windows
and Linux x86-64 checks use static disassembly.

A host replay of the bundled `world.plot-scene` rule checked the five
type-0 bulletin IDs against the English catalog and the lower and upper
successor hours. The existing `campaign-startup-contract` covers the
queued reports and save/reopen in the standalone game.

#### Paired unaligned warnings and reports

A windowed macOS 1.6.9 probe continued from the
[repeated Infiltration save](#repeated-leader-and-infiltration-offers).
The two unaligned ShinyHammer dispatches led to two saved warning
deadlines. The probe used the native Leader factory and grant routine
to give the Player two assignments for objective 2. It reopened the
save and dispatched the queued scenes through `0x1001427f0`, checking
the strict date boundary and reopening after each due batch.

Each Act 5 warning published one report and queued its own launch.
Each launch removed the first Leader assignment and scheduled the
damage report. The ordinary assignment list, completion bits, program
versions, infection state and inbox stayed intact. The two damage
reports produced identical Act 6 scene 1 deadlines. Both statements
published on the same dispatch tick, with separate verdict deadlines.
Both verdicts and both retrospectives published. The final reopen
retained phase `(6, 3)` and an empty campaign queue.

The warning, unaligned launch, damage report and Act 6 handlers are
macOS `0x100121690`, `0x1001217e0`, `0x100122070`, `0x1001226c0`,
`0x100122820` and `0x100122980` in revision
`1792887617858:2b0e7620:81`. Linux revision
`1792877132011:57ded7a6:28` has the same operations in
`0x08145e90`, `0x0814d700`, `0x08149440`, `0x081492b0`,
`0x08149120` and `0x08145950`.

A synthetic standalone session supplied the captured campaign dates
and hour results to the default `world.plot-scene` provider through
`GameSession::prepareWorldUpdate`. It matched all 12 dispatches in 11
batches, ten dated report publications, both assignment removals and the
remaining deadlines at each save and reopen. The replay isolates the
campaign events from ordinary world updates. For the tied statements it
uses the two observed successor dates as a pair.

`campaign-startup-contract` stages two warnings 30 seconds apart in an
unaligned branch of the generated session. It uses the live world update and
the regular save slots through both retrospectives. It checks the strict date
boundary, both copies of each successor, the dated bulletins, and retirement of
both sets of Darwin, Jury and ShinyHammer assignments. The branch defers
ordinary scheduled work and clears pending recipient mail to isolate those
campaign effects. It uses the standalone RNG.

#### Act 5 retirement of repeated ARC assignments

In Linux `/Linux/uplink.bin.x86` revision `1792877132011:57ded7a6:28`,
`PlayerFailsSpecialMission` at `0x08146510` scans the Player's list in order,
compares the raw description, and returns after removing the first match.
The macOS equivalent at `0x100122df0` in `/macOS/Uplink` revision
`1792887617858:2b0e7620:81` uses the same loop. Both run before the faction
branch in Act 5 scene 2.

A windowed macOS 1.6.9 run reopened the paired Darwin deadlines and
selected ARC before dispatch. The scheduler then issued two Darwin, two
Jury and two ShinyHammer assignments through their Act 4 factories.
It saved both Act 5 warning deadlines. The probe switched the saved faction
to unaligned before Act 5 to isolate assignment retirement from equipment
delivery and outbreak events. Each warning queued a launch on a different
date. Both launches stayed queued at equality and ran one second later.
Each removed the oldest row of objective 6, 7 and 8 while keeping all other
assignments in order. Reload preserved the remaining rows and pending
deadlines after each launch. The completion mask, balance and inbox count
were unchanged at dispatch. The window measured 923 × 717 on a
1792 × 1120 display.

The standalone campaign startup check issues two assignments for each of the
three objectives through the base scene provider before its two live ARC
launches. It verifies that each launch removes the expected three rows while
preserving the completion state, balance and access grants. The same journey checks
both GrandTour grants, equipment, deadlines and reloads.

<a id="campaign-delivery-objectives"></a>
`PlayerContactsARUNMOR` at `0x08151950` and `PlayerContactsARC` at
`0x08151e90` dispatch the relevant campaign delivery claim after its
body and campaign-state checks. `IsMissionComplete_ARCInfiltration`
at `0x0814fa60` and `IsMissionComplete_Darwin` at `0x0814f3c0`
resolve the destination by its generated File Server name.
Each walks the bank's physical file-entry extent using
`DataBank::GetDataSize` at `0x081119e0` and `DataBank::GetDataFile`
at `0x081128f0`. It skips holes and entries with nonzero encryption,
checks a title substring, and parses a number with `%s %d.dat`.
An index from 0 through 9 contributes its file size on the first match.
A zero total sends a retry message. A successful total contributes to
the relevant campaign value, settles the assignment and schedules a successor.
The scan leaves the delivered files intact. The read used the pinned Linux
program at revision `1792877132011:57ded7a6:3`.

Selected reply rules inspect a captured File Server by raw name or address.
The scoped file queries preserve sparse ordering and exact title, encryption
and size. The selected rule owns matching, aggregation and consequences.
[Delivery-bank evidence hosts](../content/mail.md#delivery-bank-evidence)

##### Campaign delivery-bank name order

The two Linux checkers above call `World::GetComputer` at `0x081706a0`.
Its name-tree search at `0x08170220` stops at the first exact match. The
checkers then read the matched computer's embedded bank at offset `0xf0`.
They check neither the computer's running flag nor its entry screen.
The macOS checkers at `0x100125570` and `0x100123bf0` follow the same
path through `0x10014b850` and read the bank at offset `0x128`. Ghidra
revisions `1792877132011:0c9fe5fc:3` and `1792887617858:aebc3458:3`.

In windowed macOS 1.6.9, the debugger registered two same-name computers
at distinct addresses using `0x10014b4b0`, staged the assignment and
reopened each private save. In these fixtures, native reload changed
which address the name index returned. Both queued claims used the first
exact match at receipt time. An empty bank on that offline computer
produced a retry even with 90 readable Gq at the other address. Adding
30 Gq there for Infiltration or 45 Gq for Darwin paid the respective
assignment, raised the program version by 1.0 and drew one bulletin
deadline. Both banks and the settlement survived another reopen. The
debugger submitted the claims through native mail and invoked the
recipient update directly.

The Linux File Server factory at `0x081572e0` and Darwin issue path at
`0x08147130` reuse the named computer. `World::Save` at `0x08170470`
writes the computer tree through `SaveBTree` at `0x08058a70`. The value and
key walks at `0x08059f00` and `0x08059b80` use preorder. `World::Load` at
`0x08170530` reinserts the records in that order through `0x08059460`.
Equal keys insert to the left and therefore retain their first match
across a Linux save and reopen. Ghidra revision `1792877132011:0c9fe5fc:3`.

<a id="linux-darwin-same-name-delivery-after-reopen"></a>
A staged replay in the pinned Linux x86 GOG program ran the tree writers and
readers above and `Computer::Save` / `Computer::Load` at `0x0810a340` /
`0x0810a570`. The fixture registered two ARC File Servers with the same name,
placing the offline server first, then loaded the saved tree in a fresh
emulator. The compiled Act 4 scene 7 issued the login, delivery link and code
for the first server. It placed the nine encrypted fragments on the Darwin
Research Associates LAN and queued scene 2.

After reloading the issued tree, the compiled ARC reply retried with an empty
bank on the granted server and 90 readable Gq on the second server. It issued
no award, resolved no objective and added no deadline. The fixture put 45
readable Gq on the granted server and saved and reopened the tree again. The
reply then paid 15,000 credits, raised Revelation from 1.5 to 2.5 and used one
draw to schedule scene 10. A fresh emulator loaded the native plot and scheduler payloads and
retained the resolved objective, Revelation version and bulletin deadline.

The fixture supplied the held date and raw draws. Adapters modeled the
computer file and account subrecords, carried the assignment across the
tree reloads, and captured payment and mail. The compiled replay checked
the stored computer name order and the plot and queue payloads. The
`campaign-startup-contract` on macOS checked the same grant and settlement
through standalone profile reopening.

A separate windowed macOS probe registered two type-0 File Servers
with the native login and Files pages. It reopened them and called
the Darwin issue scene. The scene wrote the account and both the
delivery link and code to the address chosen by the factory at
`0x100139b70`. Another reopen kept the grant at that address but
changed the first equal key in the native name index. A claim with
proof at the granted address retried. The same claim paid once the
currently selected bank held 45 Gq. This was a staged duplicate-name
save. The normal factory reuses an existing name.

The standalone base pack enables `campaign-delivery-bank-v1` on
`world.plot-reply`. `incoming-mail-contract` verifies selection in
standalone's saved computer order, including an offline first match
without a File Server layout. A replacement using the earlier contract
still has the File Server layout requirement. `campaign-startup-contract`
reopens two same-name type-0 File Servers and verifies issue and settlement
at the granted address using the Linux ordering.

#### Agent directory program and data

The pinned Linux x86 revision `1792877132011:57ded7a6:8` creates the directory
executable in `GenerateUplinkInternalServicesSystem` `0x0815f5e0` as a
size-2, version-1.0 type-2 file in software category 10. The constructor
puts nine size-5 type-1 fragments into the same bank, each with encryption 7
and compression 0. It formats the name for index 4, then skips insertion
and continues at 5. macOS revision `1792887617858:2b0e7620:3` does the same
at `0x1001343f0`, formatting 5 into the buffer immediately after 4 and
before allocating the next file. The constructors furnish indices 0–3 and
5–9. The Windows retail constructor at `0x004d5ec0` in revision
`1792874248630:d5580f73:3` guards the insertion with an explicit index-4
test. Linux x86-64 at `0x004f77a0` in revision `1792874149574:69fb315e:3`
formats index 4 and replaces the buffer with index 5 before allocating the
file. See the [binary identities](#lan-file-server-slot) for those builds.

In Linux revision `1792877132011:57ded7a6:28` and macOS revision
`1792887617858:2b0e7620:3`, all direct references to the numbered
format string lead back to these constructors. References to the bare
marker lead to the directory reader and settlement checker. Ghidra reports
the same split for Windows at `0x005a902c` and `0x00586364`.
Linux x86-64 disassembly shows the numbered format at `0x005634fe`
referenced only by its constructor and the bare marker at `0x0053f32d`
by the reader `0x00489c10` and checker `0x004cca10`. A literal scan of
the mounted retail archive members and Linux `world.dat` found no
additional marker. The inspected stock banks omit part 4.

A controlled macOS 1.6.9 startup at seed 123456 observed ten successful
insertions into the same bank. LLDB read the Data values at the constructor's
calls to `0x1000dfe60` and checked each return. The reader comes first,
followed by parts 0–3 and 5–9. A standalone opening with the same retail
resources matched their order, types, sizes, encryption, compression,
version bits and software category through save and reopen.

`TaskManager::RunSoftware` `0x080dbd50` takes the exact raw executable
name, stores its installed version and registers its task. The task's
`CreateInterface` `0x080e43f0` calls `UpdateLists` `0x080e3e40` before
the opening script. The list takes Agent and Player rows from the person
tree and orders them by bytewise handle. For a zero-based row it truncates
`10 × row / row_count` to choose one of ten parts. The x87 control word
at `0x080e4222..0x080e423b` confirms truncation. A pass over the Player's
file slots records a part as absent, encrypted or readable. Later matching
slots replace earlier ones. A readable part supplies the real name for
that row. The Player's own row always keeps the name hidden. Linux
`UpdateLists` at `0x080e3e40` and macOS `0x100094020` look for the raw
marker with `strstr` and parse the whole title with `%s %d.dat`.
The integer assignment precedes the suffix match. Both readers accept
0–9 and use the encryption field to choose the displayed state.
The standalone reader rejects failed conversions instead of using
the native routine's unchecked temporary integer.

The opening script `0x0805e4c0` schedules a seven-day callback while the
objective is incomplete. The [notification mapping](session-start-date.md#opening-notifications-and-object-updates)
covers the objective and pending-assignment checks at callback time. The
[standalone directory](../content/tasks.md#agent-directory) reads the saved
fragments through a paged view. `agent-directory-contract` checks
software launch, recognition of renamed fragments, last-slot precedence,
rejection of malformed numbers, and reconstruction from the saved files. The
[default file initializer](../content/files.md#remote-banks-and-one-time-file-initialization)
creates the Internal Services bank before warm-up. The startup check verifies
the executable, nine fragments and absent part 4 in a new world and after
reopening. The [selected launch rule](../content/tasks.md#agent-directory-launch-rule)
uses a campaign scene for the seven-day deadline. The Desktop check covers
the initial launch, equal-date insertion order, reopening, the completed
objective gate, and rollback when a replacement fails after scheduling.
The due callback issues a destination and temporary account. The acceptance
check also covers dispatch after reopening, equal-date callbacks, a deferred
opening scene, saved assignment grants and signing in to the issued File
Server through UserID. The same journey reports the delivery through the
employer mailbox after copying files to that server.

#### Campaign variable delivery awards

The special delivery branch of `MissionGenerator::IsMissionComplete_Special`
at `0x0812f940` checks objective 10 on the pinned Linux program at saved
revision `1792877132011:57ded7a6:8`. The recipient's `Person::Update`
at `0x08163a20` compares the incoming message's recipient with the assignment
contact and checks the body for the assignment description before dispatching
completion. At Linux revision `1792877132011:57ded7a6:28` the special
checker compares the assignment description with objective 10 and checks its
completion bit before resolving the File Server. When the bit is set, it
sends the employer's withdrawal response and returns true. `Person::Update`
then removes the assignment. No bank is inspected, ratings and balance stay
as saved, and no scene is scheduled. The standalone rule checks the saved
objective number and uses `plot.directory.withdrawn-details` for this reply.
The directory check reopens a fixture with objective 10 completed, its
assignment retained and its server link removed, then dispatches the claim.
The native recipient checks the directory and ordinary assignments in the
same list. After removal it increments the list index. The
[selected mail rule](../content/mail.md#campaign-assignments-in-recipient-order)
invokes the directory reply from that scan. The mixed-report fixture confirms
employer replies and balance and rating changes in assignment order. It also
checks the entries skipped after each removal, including an adjacent
Directory assignment skipped after ordinary settlement.

A headless native replay queues two matching reports in one employer
mailbox, then calls `Person::Update` twice. The compiled recipient,
ordinary deletion checker and Directory checker run against a staged
delivery bank. The probe captures outgoing mail and credit calls and
reads the assignment and incoming-message lists after each visit.

With five assignments in list order, the first visit settles ordinary
payments of 101 and 404 credits around the 46,200-credit Directory
award. It skips the two assignments shifted by removal and leaves the
second report queued. The next visit settles the 202-credit assignment
and leaves the 303-credit assignment. With the Directory assignment
directly after the 101-credit deletion, the first visit settles only the
two ordinary claims and leaves Directory pending. The next visit
settles Directory, subtracts 200 Neuromancer points and queues one
type-13 follow-up. The standalone Directory fixture saves and reopens
the skipped assignment and queued report before settling the second
visit.

For a pending objective, the special checker resolves the File Server by the
first completion field at Linux Mission offset `+0x184`. The issue script
`Script71` at `0x0805df90` calls `Mission::SetCompletion` `0x08104e80`
with the File Server address, then gives a navigation link through
`0x08105220`. `Mission::Save` `0x081044b0` writes that field and the link
list at `+0x2e0` separately. The macOS issue callback `0x100016450` writes
the corresponding field at `+0x1a8` through `0x1000d5660`. The settlement
check at `0x100111c60` reads it to select the bank. Ghidra
revisions `1792877132011:57ded7a6:28` and `1792887617858:2b0e7620:81`.

The checker counts the first unencrypted file for each
numbered fragment 0 through 9 and sums their sizes. A zero sum leaves the
assignment active, with a distinct response when the unencrypted reader
program is present.

The positive branch at `0x0812fbef..0x0812fc85` converts the sum to a
percentage of 50 units, truncates it, and uses that percentage of 37,500
credits. The two x87 conversions truncate toward zero. The reader adds
12,500 credits, and signed division and multiplication round the result to
a multiple of 100. The macOS counterpart at `0x100111c60` also uses
the first decrypted file for each part and recognizes the reader separately.
At the nine constructor sizes, 45 units gives 90 percent coverage. Replaying
the Linux x87 operations and the macOS binary32 operations gives 33,700
credits for those parts or 46,200 with the reader. These are arithmetic
replays from the constructors and delivery checks. The Linux decompilation
at revision `1792877132011:57ded7a6:28` shows the positive
branch assembling its employer receipt from `0x0812fc98` and sending it
before `Person::ChangeBalance` and the −200 Neuromancer change. The receipt
uses a dedicated clause for exactly 100 percent. For other values it reports
`(percent / 10) * 10`. It acknowledges the reader or explains its absence
and distinguishes a full 50,000-credit award from the calculated award.
`Person::Update` at `0x08163a20` removes the reported assignment after a true
return. This branch applies no Uplink rating change. The branch sets bit
`0x400` and schedules type 13 seven days from completion.

The [selected award host](../content/mail.md#variable-awards-for-delivery-replies)
allows a reply to compute its own payment from the delivery bank and supply
independent rating deltas. The [default directory rule](../content/mail.md#directory-delivery-claims)
now settles objective 10 through the same owners. Body 136 stores the
completion destination in the mission target. The standalone test puts a
different site first in the links, reopens the assignment, and checks that
the claim still pays from the captured File Server. A legacy check settles
from the first link. The Lua parser ignores a
fragment when integer conversion fails. The native branch uses the parsed
integer without checking the conversion result. The directory check covers a
malformed title, an encrypted first copy, a readable duplicate and a
reader-only retry. It checks receipts for 33,700 credits without the reader
and 46,200 with it, plus the 50,000-credit wording using a synthetic tenth
part. The journey reopens the pending report and the paid save, then
checks the five status changes, an affected company's new
administrator, one news item and the consumed deadline.

#### macOS Agent Directory award and follow-up

A windowed macOS 1.6.9 probe used revision `1792887617858:2b0e7620:3`.
The debugger invoked the Directory window's launch action `0x46`
through `0x100012610` twice on the same game date. Both type-12
deadlines were seven days later. Native reload retained both. The
scheduler kept them at equality and dispatched them one second later.
The type-12 handler at `0x100016450` issued one assignment and skipped
the repeat. The issued File Server had 100 units and one account.
Reopening retained the server, link, code and matching briefing.

The debugger staged the files and sent a matching report through
`0x10013b8d0`. The employer's mailbox handler `0x10013d690` called the
delivery checker at `0x100111c60`. The unencrypted reader with one
encrypted part produced a retry. All nine readable stock parts plus the reader
reported 90 percent coverage, credited 46,200, left the delivery bank
intact, and removed the assignment. The raw Uplink score stayed the
same and Neuromancer fell by 200. Repeating the report yielded no
second award. Launch action `0x46` stopped adding deadlines.

Native reload retained the payment, objective bit and type-13 deadline
seven days after settlement. The scheduler kept the deadline at
equality. At deadline plus one second, the handler at `0x100016be0`
changed five people from active status to status 2, published one
type-0 bulletin and consumed the deadline. Reload retained the statuses
and bulletin.

A second windowed probe at revision `1792887617858:2b0e7620:81`
delivered the nine stock parts, a synthetic 10 Gq part 4 and the reader.
The native recipient reported 110 percent coverage and credited 53,700
for 55 Gq. The completed objective, preserved bank, −200 Neuromancer
change and seven-day follow-up matched the ordinary success branch.
Reload retained the award and deadline, and a repeated claim sent no
reply. The debugger staged the files and submitted the report. The
standalone Directory check uses the same sizes and verifies the award,
receipt and follow-up through the selected mail update.

##### Directory payout rounding across builds

The pinned Linux x86 award at `0x0812fbef` keeps the percentage and credit
calculations on the x87 stack until each truncation to an integer. The
macOS 1.6.9 award at `0x100111f6a` and the [pinned Linux x86-64 award](session-start-date.md#testing-the-second-pass-on-matched-opening-prefixes)
at `0x004ccc5a` calculate coverage in binary32. They divide the resulting
integer percentage by 100 in binary32 and widen the quotient to binary64
before multiplying by 37,500. All three truncate credits before the
optional 12,500 reader bonus and round the payment down to a multiple of 100.

A compiled macOS probe replayed the arithmetic for totals from 1 through
the default delivery bank's 100 Gq capacity, with and without the reader.
The coverage percentages agree across all three builds. Linux x86-64 and
macOS pay 100 credits less than Linux x86 at 23 totals. At 2 Gq, all three
calculate 4 percent before rounding the receipt down to 0. Linux x86 pays
1,500, or 14,000 with the reader. Linux x86-64 and macOS pay 1,400, or
13,900 with the reader. The 45, 50 and 55 Gq examples agree across all three.

The Linux x86-64 checker uses the zero-total retry at `0x004ccef6`,
including reader-only delivery. On success it sends the receipt
(`0x004ccded`), credits the award (`0x004cce22`) and queues the type-13
follow-up seven days later. These are static reads and arithmetic replay.

The [pinned Windows checker](#stock-creation-and-profile-loading) at
`0x0047e040` keeps its payout arithmetic on the x87 stack
(`0x0047e37e`). The CRT startup call at `0x0054566b` reaches the
initializer at `0x00541196`, which sets the x87 precision field to
`0x0200` for a 53-bit significand. The conversion helper
(`0x005411c0`) either stores binary64 for SSE2 truncation or truncates
through its x87 fallback. A macOS x87 replay with that precision gave
the same payouts in both conversion paths across 1–100 Gq. Windows
differs from Linux x86 at nine totals. At 29 Gq with the reader it
credits 33,800, while the other three builds credit 34,200.
All four agree on the 45 Gq constructor total.

On success, the Windows checker credits the award, subtracts 200
Neuromancer points and sets completion bit `0x400`. It then schedules
type 13 seven days from completion. The recipient calls the checker at
`0x004963bd`, removes the assignment on a true return and advances
the index. The next assignment in the original list is skipped.

A headless probe runs the pinned Linux x86 checker
`MissionGenerator::IsMissionComplete_Special` at `0x0812f940`. It stages
files in the native delivery array, runs the compiled scan and payout,
and captures the outgoing message and credit calls. The score update,
completion bit and scheduled event use the compiled state changes.

At 2 Gq the checker requests 14,000 credits with the reader and 1,500
without it. Both receipts report 0 percent. At 45 Gq without the reader,
it requests 33,700 credits and reports 90 percent. A successful claim
preserves the delivery, subtracts 200 Neuromancer points, sets bit
`0x400` and queues one type-13 follow-up. A claim at 11:19:01 on
24 March schedules 11:19:01 on 1 April on the
[30-day calendar](game-calendar.md). Empty and reader-only deliveries
return incomplete and send a retry without applying those effects.
A second direct call on a completed claim sends the withdrawal notice
without repeating settlement.

The standalone `agent-directory-contract` stages the 2 Gq delivery
with the reader and checks the 14,000-credit award and 0-percent
receipt through the selected mail update. It also checks the
withdrawal of a retained assignment without a second settlement.

##### Directory follow-up with one eligible Agent

Linux x86 `ScriptLibrary::Script72` at `0x0805de70` calls
`WorldGenerator::GetRandomAgent` at `0x08156aa0` five times. It sets
each selected person's status to 2 before the next call. The selector
rebuilds its eligible pool each time and calls `GenerateAgent` when
that pool is empty. Ghidra revision `1792877132011:0c9fe5fc:3`.

A debugger-staged macOS 1.6.9 probe reopened a private first save with
Directory completion recorded, one targetable active Agent with a
positive Uplink rating, and a pending type-13 notification. In a
1024 × 796 window, the native scheduler at `0x1001427f0` held the
event at its deadline. One second later, the follow-up at `0x100016be0`
set the remaining eligible Agent and four newly created Agents to
status 2. The dispatch consumed 787 draws on this fixture and published
one dated type-0 bulletin. It preserved the unrelated deadlines, Player
balance and assignments, campaign phase and completion bits. The five
status changes, four births, bulletin and remaining queue survived reload.

The pinned Linux `Person::SetStatus` at `0x08164a20` writes the status
and calls administrator replacement for nonzero values. A due
`AttemptMissionEvent::Run` at `0x08168240` resolves the saved name and
enters `Agent::AttemptMission` at `0x08100b10`. Dispatch uses the
current queue head. The remove-computer case calls `0x080fffd0` before
the queue removes that head. The macOS setter at `0x10013c2d0` and
named dispatch at `0x100140900` keep the same separation. Its attempt
handler at `0x1000d0cc0` reads the current mission list.

###### Directory and Agent attempt at one deadline

The pinned Linux x86 program `/Linux/uplink.bin.x86` inserted a type-13
Directory notification and a named Agent attempt at 11:19:00 on 22 March
2010. The Ghidra probe started from one eligible Agent with a shutdown
mission at the head of a two-mission queue. It used the compiled scheduler
to insert the tied events with a later unrelated plot event. The compiled
`EventScheduler::Save` at `0x08169d40` and `Load` at `0x08169d90`
reconstructed the three event objects with the same order, dates and
payloads in a fresh list.

The scheduler held both tied entries at equality. A second later, the
Directory notification retired the eligible Agent before the attempt
looked up that Agent at status 2. The attempt shut down its target and
removed only the mission head. Reversing insertion order made the attempt
run at status 0 before retirement. Each order left the unrelated event,
one dated type-0 Directory bulletin and five status-2 changes. The campaign
phase and objective mask stayed unchanged.

The compiled Agent selector retried its pool after each retirement and
made four calls to the birth factory. The probe supplied the new Agent
records at that boundary and modeled the administrator replacement and
connection calls. It ran the scheduler and mission list operations, the
status and running-state writes, and bulletin creation.

A separate read-only replay ran the compiled mask-8 selector
(`WorldGenerator::GetRandomComputer` at `0x0815a0d0`) with two
targetable banks, supplying the names, lookups and a zero RNG sample.
It selected the first bank with both running. After
`Computer::SetIsRunning` at `0x08109a50` stopped that bank, the eligible
count fell from two to one and the same sample selected the second bank.
Both calls used one draw. The game uses this selector for
[new accounts](financial-missions.md#financial-account-selection).

The standalone `campaign-startup-contract --case directory-tie` runs
both saved callback orders. It stages a shutdown targeting one of two
eligible banks to make dispatch order visible in the four new Agents'
accounts. Retirement first lets a newborn open an account at the target.
Attempt first leaves that bank offline when the births select a bank.
Both resulting saves keep the five retirements, remaining mission rows,
bulletin and unrelated deadline.

##### Directory reissue after abandonment

Windowed macOS 1.6.9 scheduled a type-12 notification through Directory
launch action `0x46` at `0x100012610`. At seven days plus one second,
the handler at `0x100016450` created one 100-unit File Server and appended
one account. The probe inserted a three-unit delivery file, stopped the
server, and applied the failure and assignment removal used by Abandon.
It used the native failure function `0x1001134e0` and list removal
`0x100035010`. The objective remained incomplete and the balance and
scores stayed the same.

Two more launches at the same world date queued two notifications for
seven days later. Both deadlines, the stopped server and the deposited
file survived reload. The scheduler kept both events at equality and
processed them one second later. Resetting the C RNG to the same seed
before both issues selected the same company. The factory at
`0x100139b70` reused the existing address without bringing the server
online. It kept the delivered file and appended one new account with
different credentials. The first issue consumed 23 draws, while the
reissue and its suppressed repeat consumed 11. The assignment, access
grant, both accounts and stopped bank survived a second reload.

The [standalone Directory check](../../tests/mainframe_access.cpp) forks
the abandoned assignment, launches the saved program twice, and reloads
before dispatch. It checks one new assignment and grant, retained file
and account records, the stopped flag and the final saved state. The
retail probe staged the delivery file and stopped flag and called the
underlying abandonment operations directly.

<a id="campaign-infection-objective"></a>
`PlayerContactsARC` at `0x08151e90` routes the reply during the relevant
campaign phase to `IsMissionComplete_MaidenFlight` at `0x0814f860`. The
helper generates the target's Internal Services name and resolves it
through `World::GetComputer` at `0x081706a0`. This lookup stops at the
first exact key in the computer-name tree. Equal names insert below their
earlier entry, as described in [the same-name lookup](#same-name-mainframe-fallback).

The completion helper guards a missing computer through
`UplinkIncompatibleSaveGameAssert` and tests whether the binary32 infection
version at `Computer+0xb8` is positive. The predicate uses the same field
on running and offline targets. The successful path completes the
assignment, sends mail, and advances the campaign. The clean branch leaves
the assignment open. These reads used the pinned Linux program at revision
`1792877132011:57ded7a6:3`.

A selected reply can resolve its own exact target and read that saved
computer observation. The rule chooses any retry and settlement effects.
[Reply hosts](../content/mail.md#computer-infection-evidence)

<a id="campaign-disruption-objective"></a>
`IsMissionComplete_ShinyHammer` at `0x0814eaa0` resolves the named LAN
through `World::GetComputer` at `0x081706a0` and guards an absent target.
It reads the running byte at `Computer+0xb6` and the pending deletion byte
at `+0x114`. The running security sweep consumes the latter byte after
publishing type-3 news. The offline sweep consumes it when bringing the
computer back online. [File deletion evidence](file-deleter.md#all-generation-and-destruction-news)

| Running | Deletion pending | Native result |
| --- | --- | --- |
| Yes | No | Send a retry message and leave the assignment active. |
| Yes | Yes | Subtract 1.0 from Faith. |
| No | No | Subtract 0.5 from Faith. |
| No | Yes | Subtract 2.0 from Faith. |

The successful branches clamp Faith to at least 0.2, send their outcome
message, set byte `PlotGenerator+0x199`, settle objective 8 and schedule
Act 4 scene 12 after `RandomNumber(3) + 2` hours. The message subject is
assigned before the flag tests, including on retry.
`PlayerContactsARC` `0x08151e90` checks faction -1 in Act 4 and matches
objective 8 after Darwin and the jury assignment. It skips an already
resolved objective. `Run_Act4Scene12` `0x08145a10` publishes a type-0
story about the Arunmor LAN disruption with no draws or successor.
These reads used Linux revision `1792877132011:57ded7a6:15`.

The [base reply](../content/mail.md#shinyhammer-reply) reads the existing
running and file-bank flags. The campaign fixture tests all four states,
the empty bank with no pending deletion, faction and claim priority,
mail order and the bulletin after reopening.

`ConsoleScreenInterface::RunCommand_DELETEALL` at `0x08091f80` formats the
physical computer's file bank from the delayed USR callback.
`RunCommand_SHUTDOWN` at `0x08090390` skips `Computer::SetIsRunning(false)`
for class 15, even on the failed-kernel disconnect path. The resulting
Arunmor LAN state falls in the running, deletion-pending row above.
The campaign startup check starts with known links, unlocked nodes and
the Proxy and Firewall disabled. It follows the generated route, completes
both main-server challenges, erases USR through Console and checks the
shutdown exception.
The mail update then pays objective 8 from the earned flag and saves the
deletion report and follow-up deadline. The check uses the session entry
points for Console and disconnect. The [LAN main-server check](#lan-main-server)
covers the on-screen command and disconnect sequence separately.

#### macOS ShinyHammer issue and settlement

A windowed macOS 1.6.9 probe used `/macOS/Uplink` revision
`1792887617858:2b0e7620:3` and a copy of the
[Act 4 Leader checkpoint](#macos-tracer-expiry-and-leader-handoff). With
faction set to ARC, scene 9 at `0x100120f80` called the factory at
`0x1001291b0`. The Arunmor LAN retained its prior files and gained ten
numbered Faith data files with sizes 1–10 and encryption levels 0–4.
Objective 8 had difficulty 15, a 30,000-credit payment and ceiling, and no
links or codes. The first Act 5 deadline was 10 days and 8 hours later in
this run.

The probe reopened the issued save for each case, staged the LAN flags,
and submitted through the native ARC contact handler at `0x1001233e0`.
The reply at `0x1001249e0` matched all four rows above. An empty running
bank with its deletion flag clear still gave a retry, and offline deletion
at Faith 0.7 left Faith at 0.2. Each successful case credited 30,000 once,
retired the objective and queued scene 12 two to four hours later. A
second submission in the running deletion case left the balance and
deadline unchanged.

Native reload retained the settlement and the exact deadline. Advancing
the clock to one second past it dispatched scene 12 at `0x1001212d0`,
which passed a type-0 bulletin to the news publisher at `0x1000d4fd0`.
The retail cases used debugger-staged flags and replies. The standalone
Console check above covers earning the deletion flag through the LAN route.

##### Generated ARC ShinyHammer continuation

The generated ARC check follows the paid Jury save through the
ShinyHammer grant, including the ten Faith fragments on Arunmor's LAN.
The fixture supplies the credentials and starts with discovered nodes,
unlocked locks, and the Proxy and Firewall disabled. The session
traverses the generated LAN, completes both main-server challenges and
erases USR through Console. The LAN stays online. The queued claim reopens with the pending deletion and
pays 30,000 credits on the next recipient update. It reduces Faith by
1.0, preserves the launch warning and runs the saved scene 12 bulletin.

The same branch follows the remaining deadlines through GrandTour's
grant with Faith 3.0 and Revelation 2.0. In read-only Ghidra, a replay
of the ARC branch of `Run_Act5Scene2` at `0x0814d700` with those
versions passed Revelation 2.0 to `Data::SetDetails` and queued the
first outbreak at plus two minutes and defeat at plus 15 minutes. The
probe intercepted mail and assignment publication while executing
native date arithmetic and scheduler insertion.

The fixture reopens with the issued executable and uploads it to clean
targets through File Copier. It supplies the target credentials and uses
Firewall Bypass before running the payload in Console. The Linux
`RunRevelation` wrapper at `0x0814e470` disconnects the player from the
primary address for either version. `InfectWithRevelation` at `0x08109d00`
skips shutdown, file formatting and log clearing above version 1.0.
The test checks disconnection, continued target operation and file
preservation on the 2.0 branch, and shutdown and formatting on the
separate 1.0 branch.

The paid ARC branch saves the twentieth distinct infection and the
ten-second victory deadline ahead of both original deadlines. After
reopen, the exact-deadline tick leaves the event pending. The next
tick settles GrandTour for 50,000 credits and freezes the session.
Both branches save `ARCAJBIMOHBBKAECBAM`, which matches a read-only Ghidra
replay of Linux `Game::GetWinningCode` at `0x0805a680` with the generated
profile's mask `0x3882485c`. See [GrandTour victory](#grand-tour-victory)
for the native settlement and code calculation.

##### Paired Linux ShinyHammer claims

The pinned Linux x86 replay entered `PlayerContactsARC` at
`0x08151e90` with a staged objective 8 assignment and Arunmor LAN.
Standalone issued the assignment, staged the same running and deletion
flags, and saved and reopened the queued Player reply. The running LAN
with a clear deletion flag retained its assignment and 2.5 Faith even
with an empty file bank. It sent one retry and used no draw.

Running deletion, shutdown alone and shutdown with deletion all matched.
Starting from Faith 2.5, the resulting values were 1.5, 2.0 and 0.5
respectively. With the LAN offline and deletion pending, an initial
0.7 stopped at the 0.2 floor. Each successful reply retired the
assignment, set objective 8 and used one draw to queue scene 12 for
11:00:20 on 24 May 2010. The native bank and rating adapters recorded
30,000 credits, +15 Uplink and -15 Neuromancer. Standalone published
those same changes and reopened each successful save at 32,400 credits.

Fresh Linux headless processes reopened the compiled plot and scheduler
payloads. Neither replay dispatched the bulletin at equality. At 11:00:21
each successful case published one type-0 report without a draw or successor.
The standalone save retained its independent Act 5 warning.

##### ShinyHammer at the security sweep

Linux x86 `World::Update` at `0x081702f0` visits the person tree before
calling the scheduler at `0x08169ce0`. The type-3 notification at
`0x0816cd70` calls `Computer::CheckForSecurityBreaches` at `0x0810aec0`,
which publishes a running computer's deletion report and clears the
flag read by the ShinyHammer checker at `0x0814eaa0`. Ghidra revision
`1792877132011:0c9fe5fc:3`. The macOS 1.6.9 world update at
`0x10014be20` also calls the person sweep before the scheduler at
`0x1001427f0`.

A windowed macOS 1.6.9 probe started from a private copy of the seed-123456
first save. It issued ShinyHammer through scene 9, formatted the running
Arunmor LAN's bank, and saved a due security notification. One branch
also sent the matching claim to ARC before saving, while a second branch
sent it after the first world update. Both branches ran the normal world
update after reopening, with the clock advanced past the saved deadline.

| Claim sent | Award | Faith | Objective 8 |
| --- | ---: | ---: | --- |
| Before the due sweep | 30,000 credits | 1.5 | Settled and scene 12 queued |
| After the sweep | 0 credits | 2.5 | Retry and assignment retained |

Both sweeps published one type-3 report for the LAN, cleared its pending
deletion flag and left it running. The report, consumed mail, award state
and schedule survived a second reload. The probe staged the campaign and
advanced the clock through the debugger. The standalone
`campaign-startup-contract` exercises both orders with the deletion
flag earned through Console and a saved security deadline. On a guarded
hop it runs LAN Spoof against an allowed subnet identity before continuing
to the main server's password and voice challenges.

#### Paired ShinyHammer assignments

Linux `/Linux/uplink.bin.x86` revision `1792877132011:57ded7a6:28`
runs the ShinyHammer factory at `0x08146930` on each ARC scene 9
dispatch at `0x0814a3e0`. The factory adds ten files to the existing
bank and returns a fresh assignment. The scene appends it and schedules
Act 5 scene 1. The reply at `0x0814eaa0` uses the LAN flags and calls
`PlayerCompletesSpecialMission(this, 8)`. The corresponding macOS
`/macOS/Uplink` revision `1792887617858:2b0e7620:81` functions are
`0x1001291b0`, `0x100120f80` and `0x1001249e0`.

A windowed macOS retail 1.6.9 probe reopened the paired Jury save and
dispatched its two scene 3 deadlines to create two scene 9 deadlines.
At equality each scene stayed queued. Dispatch a second later preserved
the earlier assignment and file contents, added ten files per assignment,
and queued an Act 5 warning ten days plus 0 to 11 drawn hours later.
Both assignments, file sets and warnings survived reload. The probe set
Faith to 3.0 and staged deletion on the running LAN. The ARC reply paid
30,000 credits, retired the first assignment, reduced Faith by 1.0 and queued
one scene 12 bulletin. Both Act 5 warnings remained. Replaying the
reply after reload preserved the second assignment and first award.
The window measured 923 × 717 on a 1792 × 1120 display.

The default `world.plot-scene` provider uses `assign_repeatable_special`
for objective 8. The existing `world.plot-reply` provider settles the
first match and uses the saved resolution flag to consume repeat claims.

<a id="campaign-program-submissions"></a>
`Message::AttachData` at `0x08162ec0` constructs an owned copy of the file.
`PlotGenerator::PlayerContactsARUNMOR` at `0x08151950` gets that copy
through `Message::GetData`. In the initial submission branch it requires
a present file, executable type 2 at `Data+0x44`, and a byte-exact raw
title including its NUL terminator. It copies the binary32 version from
`Data+0x54` into the Faith version field before publishing its effects.
The [Act 3 branch](#act-3-revelation-submissions) repeats the type and title
checks before comparing the submitted version.
This read used the pinned Linux program at revision
`1792877132011:57ded7a6:3`.

In revision `1792877132011:57ded7a6:28`, `Message::AttachData` and
`Message::GetData` `0x08162ab0` access the owned file pointer at offset
`+0x0c`. `Person::Save` `0x08163d60` and `Person::Load` `0x08163f10`
serialize the inbox in list order. The Linux `Message::Save` `0x08162cb0`
and `Message::Load` `0x08162d60` serialize the addresses, text, date,
links and codes. They omit the file pointer and its data.

Standalone keeps the file value in a pending Player submission across a
restart. The reply hosts expose presence, title, type and version to the
base Act 2 and Act 3 rules. A captured NPC inbox head retains the saved
literal Body, links and codes. See the [recipient contract](../content/mail.md#campaign-replies).
[Attachment query contract](../content/mail.md#attached-programs)

<a id="campaign-notice-attachments"></a>
`PlotGenerator::Run_Act5Scene2` at `0x0814d700` constructs executable Data
and attaches it to a Player message before sending it. `Message::AttachData`
at `0x08162ec0` replaces its owned copy. `Message::Send` at `0x08163620`
sets the date, resolves the recipient and calls its message delivery method.

`Player::GiveMessage` at `0x081661d0` queues the message through
`Agent::GiveMessage`, then copies a present attachment into the Player
gateway's DataBank. `DataBank::PutData(Data*)` at `0x08112540` stores the
file only if `FindValidPlacement` at `0x08111b80` succeeds. It checks
each position in order from zero. Player delivery ignores the boolean result.
`EmailInterface::Create` at `0x08065af0` reads the attachment title from the
message when assembling the body.

These reads used the pinned Linux `/Linux/uplink.bin.x86` at revision
`1792877132011:57ded7a6:3`. Standalone uses the same delivery ordering
with an authored program, a separate saved file value and the existing
gateway placement mechanism. In macOS revision `1792887617858:2b0e7620:81`,
the Player handler at `0x10013dfd0` likewise queues the message before
calling first-fit insertion at `0x1000dfe60` and ignores that result.
Standalone treats exhaustion of its saved file ID counter as another failed
insertion. A campaign mail check reopens an exhausted bank with free slots,
dispatches two notices and verifies both attachments survive the next reopen.
The selected scene owns when and what to send.

In the pinned Linux revision `1792877132011:0c9fe5fc:3`,
`MemoryInterface::Update` at `0x0807a720` reads the Player bank's file
count at `DataBank::NumDataFiles` `0x081119d0`. `ConsequenceGenerator::CaughtHacking`
at `0x08122ff0` disconnects through `Connection::Disconnect` at `0x0811fff0`
and replaces the remote location through `RemoteInterface::RunNewLocation`
at `0x080aed20`. The local pane stays active. Standalone prepares the
updated Memory pane before committing the combined delivery and disconnect.
[Selected notice and save contract](../content/mail.md#incoming-campaign-programs)

<a id="campaign-program-versions"></a>
`GetVersion_Revelation` at `0x08143f00` and `GetVersion_Faith` at
`0x08143ef0` read binary32 values at `PlotGenerator+0x250` and
`+0x254` respectively. The constructors at `0x081515d0` and
`0x08151790` clear both fields. `Run_Act1Scene1` at `0x0814d4c0`
sets Revelation to `0.2f`. Save `0x08144340` and Load `0x081446f0`
retain the two four-byte fields independently.

Later scenes can increase or reduce either version. Delivery checks at
`0x0814f3c0` and `0x0814fa60` add file-derived totals to the respective
values. `Run_Act4Scene8` at `0x0814a600` can reduce Faith. The program
submission handler at `0x08151950` compares the submitted version with
saved Faith. At `0x0814d700` the campaign reads both values and uses
Revelation for a program handoff. These reads used the pinned Linux
program at revision `1792877132011:57ded7a6:3`.

Standalone retains its existing Revelation field and stores Faith
alongside it. Selected scenes and replies choose how to change them.
[Version hosts and save fields](../content/sessions.md#campaign-program-versions)

<a id="campaign-faction"></a>
Both PlotGenerator constructors (`0x081515d0` and `0x08151790`) clear the
signed 32-bit faction at `PlotGenerator+0x190`. Save (`0x08144340`) and
Load (`0x081446f0`) store the field independently of the two program versions.

In the initial executable submission branch, `PlayerContactsARUNMOR` at
`0x08151950` takes the version from the accepted attachment, issues the
reward and a notice, and records +1 at `0x08151ac6` before advancing the
campaign and scheduling its successor. `IsMissionComplete_MaidenFlight` at
`0x0814f860` checks the target computer for a positive infection version,
settles the ARC objective, issues a notice, and records -1 at `0x0814f945`
before updating both program versions and scheduling the successor.

`Run_Act2Scene2` at `0x0814ded0` reads zero for the unsigned-up branch.
`Run_Act5Scene2` at `0x0814d700` reads both signed values to select its
branch. The later program submission at `0x08151950` also reads the faction
alongside the stored Faith version. The pinned Linux program at revision
`1792877132011:57ded7a6:3` has only the two constructor resets and the two
reply-path stores to the field in the searched MOV instructions.

Standalone initializes the field with the campaign and gives selected
replies authority to choose a side. A saved side can drive a later scene's
mail and program handoff. [Faction hosts and save field](../content/sessions.md#campaign-faction)

<a id="campaign-phase"></a>
The constructors at `0x081515d0` and `0x08151790` zero the current act and
scene at `PlotGenerator+4` and `+8`. `Initialise` at `0x081514f0` calls
`Run_Act1Scene1` directly. That function at `0x0814d4c0` sets the initial
program version and schedules Act 1 scene 2. Both counters are still zero.

`RunPlotSceneEvent::Run` at `0x0816dc00` reads the event's act and scene
and passes them to `PlotGenerator::Run_Scene` at `0x081503d0`. The
dispatcher writes the current pair before branching to the scene. Save at
`0x08144340` and Load at `0x081446f0` store both four-byte values on the
plot generator.

`PlayerContactsARC` at `0x08151e90` reads the current pair and, after
assigning the mission in Act 2 scene 1, sets the pair to 2 and 2 before
scheduling 2 and 3. The success branches in `PlayerContactsARUNMOR` at
`0x08151950` and `IsMissionComplete_MaidenFlight` at `0x0814f860`
set the current pair to 2 and 4 while scheduling 3 and 1. Later replies
check the current act or scene while processing the next message.

These reads used the pinned Linux program at revision
`1792877132011:57ded7a6:3`. Standalone records the pair before scene
dispatch and gives selected replies a separate phase update.
[Phase hosts and save field](../content/sessions.md#current-campaign-phase)

<a id="revelation-tracker"></a>
At pinned Linux revision `1792877132011:57ded7a6:15`,
`TaskManager::RunSoftware` `0x080dbd50` dispatches
`Revelation_Tracker` to the constructor at `0x080d9e60`. The vtable at
`0x081a4388` links `CreateInterface` `0x080d9540`, `Tick`
`0x080d9a00`, `ShowInterface` `0x080d9200` and `RemoveInterface`
`0x080d93a0`. The create callback displays the listening caption and
stores wall time in the task. Tick requires a visible interface and
`time() > opened + 3`. The read timestamp stays fixed after opening.

Tick walks the tracked list at `World+0x2bc` in insertion order. It prints
the address and unpadded hour and minute from `Computer+0xbc` for each
entry with a positive infection version at `+0xb8`. A zero-length list
has its own caption. A count change starts a one-second box resize. The
title callback at `0x080d9970` selects the task and Close at `0x080d9930`
removes it. The body is read-only.

[Hacker Elite's Tracker](../content/tasks.md#revelation-tracker) uses the
corresponding whole-second presentation gate and a fixed scrollable list.
Older saves can retain an unknown history or timestamp, which the panel
reports explicitly. The Software fixture opens the saved executable,
compares the listening and result pixels, verifies ordered updates, and
checks task and control cleanup.

<a id="grand-tour-victory"></a>
At pinned Linux revision `1792877132011:57ded7a6:15`,
`PlotGenerator::Infected` `0x081451b0` appends its address before checking the
list length. For every result over 19, it calls
`Revelation_ReleaseUncontrolled` `0x081450b0`. That routine schedules
`(5, 7)` at the current world date plus ten seconds, sets `+0x26c` and
calls `TaskManager::RunSoftware` `0x080dbd50` with Revelation and its saved
version. It does not test faction, previous release or objective completion.

The launch path was rechecked at Linux revision `1792877132011:57ded7a6:28`.
`RunSoftware` installs the Revelation vtable at `0x081a4248`, assigns the
version, registers a unique task through `SvbRegisterTask` `0x0817bd00`
and selects it through `SetTargetProgram` `0x080dba10`. Registration adds
a CPU row and calls `Revelation::CreateInterface` `0x080d8980` when the
CPU interface is visible. Creation captures its clocks, initializes four
burst slots and plays `sounds/revelation.wav`.

`Revelation::Tick` `0x080d8ab0` checks `IsInterfaceVisible` `0x080d87f0`
before the greater-than-50-ms burst branch. Visibility requires an
existing `revelation <pid> 0 0` button. Creation registers no buttons,
`ShowInterface` `0x080d8770` is empty, and only the gated tick inserts
the burst buttons. The inspected cold launch therefore reaches the CPU
row and launch sound. The gated branch contains `DrawRevelation`
`0x080d8a00` and numbered sound selection. The two World constructors
(`0x08171c30`, `0x081715f0`) place the plot generator at `World+0x64`.
The ten-second wall-clock gateway loss branch tests `World+0x2d0`, the
same release flag the outbreak caller has already set before launching.

`SWInterface::SoftwareClick` `0x080812f0` finds the button's raw title and
version in the gateway bank, calls the same `RunSoftware` dispatcher and
then plays `sounds/runsoftware.wav`. `CreateInterface` captures whole Unix
seconds. Each subsequent `Tick` samples `time(0)` and takes the gateway loss
branch when `start + 10 < now` and the release flag is clear. It calls
`Gateway::Nuke` `0x081152c0`, which is also reached by the
[self-destruct driver](hardware-market.md#security-device-drivers). Then it
disconnects and resets the route, opens the disconnected screen, and calls
`EclReset` `0x08179250` to clear the button registry before returning. The
automatic outbreak caller owns victory scheduling. Standalone uses whole
seconds of the Desktop task clock and retires the triggering task after the
checked reset so its controls remain usable. The hardware page fixture checks
the installed version, both cues, the release flag, the strict deadline and
the shared hardware replacement. A replacement device provider uses its own
deadline and starting CPU.

The [standalone release task](../content/tasks.md#revelation-release)
tracks new published queue insertion IDs for the built-in campaign.
It adds the CPU row and queues the launch sound. The console fixture
covers the threshold, repeat insertions, the selected version and the
absence of launch effects from unpublished and restored events.

`Run_Act5Scene7` `0x08150370` sets the same flag and calls
`PlayerCompletesSpecialMission` `0x0814e6d0` for objective 9 before
`WinCode` `0x0805aa70` with the `ARC` suffix and `GameOver` `0x0805b5d0`.
An absent objective leaves the award untouched. The base rule publishes
the same queue, flag and settlement through the existing checked save.
The console fixture dispatches the Act 5 launch, takes the issued
assignment and uses copies of the delivered executable staged on 21
clean synthetic computers. It earns each infection through Console RUN
under a paused game clock. The twentieth and twenty-first launches queue
two equal-date victory deadlines. The fixture reopens both, verifies one
settlement and reloads the frozen report. The fixture changes the saved
contact's capitalization before reopen and checks the resulting positive
Neuromancer change. The replacement outbreak fixture
checks provider-owned state through two infection callbacks and a codec
round trip.

#### macOS GrandTour victory

Windowed retail macOS 1.6.9 (`/macOS/Uplink`, revision
`1792887617858:2b0e7620:3`) loaded a private copy of the
[Act 5 checkpoint](#macos-unaligned-act-4-handoff). The probe set the faction
to ARC and left 6 Gq of empty gateway memory. Scene 2 granted GrandTour and
placed Tracker and Revelation in the gateway. With the game clock held
fixed, the probe invoked native infection (`0x100125d50`) with the saved
Revelation 3.0 on 21 distinct clean targets.

The append at `0x100125ed0` left the release flag clear through 19
infections. Appends 20 and 21 each invoked the release routine
(`0x100129da0`), which queued scene 7 ten game seconds later, set the
flag and started a distinct Revelation 3.0 task via `0x10008e3d0`.
The live save reopened with 21 tracked hosts, the release flag and both
equal-date scene 7 entries.

At one second past the saved deadline, the scheduler ran both scene 7
entries through `0x10011c0be`. Both requested the same closure report,
with one payment through `0x10013c440`. The first dispatch set the
objective 9 bit and removed the assignment. The net bank credit was
50,000. The terminal save reopened menu screen 5 with the stored reason
and the `ARC` win prefix. The retail probe used debugger-driven infection
and timing. The standalone Console fixture above covers the player-operated
route.

The generated-first-save campaign check branches after the earned Maiden
Flight payment and Act 3 program submission. It follows the saved Act 4
and launch deadlines. The saved versions are Faith 5.0 and Revelation 1.0.
The initial interval is negative, so the first outbreak runs on the
Linux-style second pass and queues its successor one minute later.
The test takes the newly issued Revelation from gateway memory and uses
fixture credentials and Firewall Bypass to upload
and run it through Console at distinct targets with room for the file.
The clock stays fixed during the launches. The twentieth tracked infection
queues victory ten seconds later, ahead of the original defeat deadline.
The checked terminal save pays the 50,000-credit award, withdraws the
assignment and reopens with objective 9 complete. Read-only emulation of
the pinned Linux code generator at `0x0805a680` returns the same
`ARCAJBIMOHBBKAECBAM` code for the generated mask `0x3882485c`.

##### macOS GrandTour continuation from paid ShinyHammer

The windowed macOS 1.6.9 replay resumed a private copy of the paid ShinyHammer
save from the [Maiden Flight through Jury continuation](#macos-arc-continuation-from-maiden-flight-through-jury).
The executable matched the SHA-256 recorded there. The input save had SHA-256
`c3c47460b6f2fca0fcdf4bb107eb4135069da1d6fff1cc28337822fde378a090`.
It reopened after scene 4.12 with objectives 5–8 and 87,700 credits. Scene 4.12
had appended two stories, including the matching ShinyHammer bulletin.

The scheduler held scenes 4.15, 5.1 and 5.2 at their saved deadlines and
dispatched each one second later. Scene 5.2 at `0x1001217e0` issued GrandTour
with Revelation 1.0 and Faith 2.2. It queued the first outbreak at 60 seconds
and defeat at 900 seconds. The released flag was clear when the game saved
and reopened the assignment.

The replay invoked native infection registration at `0x100125d50` on
distinct targets with the clock held fixed. The twentieth tracked infection
set the release flag and queued victory ten seconds later. Reopening retained
the flag, tracked count and assignment. Scene 5.7 at `0x100122670` held at
equality, then paid 50,000 credits, retired the assignment and set objective 9.
A separate process reopened the terminal report with the same description and
full winning code. The input save was unchanged.

This follows the saved campaign across processes. The replay advances the
clock at scheduler boundaries, seeds the process RNG for selected stages and
uses debugger-driven infection. The earlier Darwin and Jury prerequisites
were staged. The generated ARC route above covers standalone Console actions.

##### Tied victories with two GrandTour assignments

Linux `Run_Act5Scene7` at `0x08150370` and macOS at `0x100122670` call
their settlement helpers at `0x0814e6d0` and `0x100122a20`. The helper
finds the first matching assignment and pays its saved terms. It sets
the objective bit after removing the assignment. A later call can settle
another assignment with the bit already set. Ghidra revisions
`1792877132011:0c9fe5fc:3` and `1792887617858:aebc3458:3`.

A windowed macOS 1.6.9 check issued two assignments through scene 2,
staged three tied victory callbacks and saved before dispatch. On reopen,
the native scheduler left all three pending at equality. One second
later it consumed the batch, removed both assignments and credited
100,000 in total. The third callback had no assignment to pay. Reopening
the terminal save retained the ending reason and the ARC victory marker.

The standalone `seizure-ending-contract` checks payment, both scores,
assignment removal, consumption of the three callbacks and the reopened
terminal report. Its scene uses the repeatable settlement hosts.

##### Cleanup before the queued GrandTour victory

A windowed macOS 1.6.9 check issued GrandTour in a copied profile and staged
20 infection registrations at version 2.5. The twentieth call to the native
registration routine, `0x100125ed0`, queued scene 7 for ten seconds later.
The probe scheduled scene 5 five seconds before the victory and set
Faith to 3.0. It saved and reopened with both events pending.

The scheduler waited at the cleanup deadline. One second later, scene 5
at `0x1001221d0` used one draw to pick a host and disinfected it through
`0x100125e00`. The tracked count fell to 19. The release flag, assignment
and victory deadline survived another reload. At the victory deadline
equality still held. One second later, scene 7 at `0x100122670` passed
objective 9 to the award helper at `0x100122a20`. It paid 50,000 credits,
removed the assignment and set the completion bit without drawing RNG or
rechecking the infection count. The terminal save reopened the victory
report and kept the ARC marker. Ghidra revision `1792887617858:aebc3458:3`.

The standalone Console journey earns 21 infections, reopens two victory
events and dispatches two cleanup ticks that leave 19 infected hosts.
It checks both victory deadlines and insertion IDs across the cleanup and
a second reopen, then verifies settlement of one issued assignment and
the saved ending.

#### Revelation release without a GrandTour assignment

In Linux revision `1792877132011:57ded7a6:28`, `Infected` (`0x081451b0`)
tests the tracked count after appending the new infection. Above 19 it
calls `Revelation_ReleaseUncontrolled` (`0x081450b0`), which queues scene 7
ten seconds later and starts the local executable. Neither reads faction
or assignment state. Scene 7 (`0x08150370`) calls the award helper
(`0x0814e6d0`), then records the `ARC` win code and ends the game. The award
helper returns before payment, rating changes or the completion bit if
there is no matching assignment.

`console-page-contract` branches from 19 infections earned through Console.
It abandons the assignment, sets the saved faction to unaligned, reopens,
and runs the twentieth infection through Console. The release deadline
survives reopening and produces the frozen ending and `ARC` code. The
balance, ratings and objective mask retain the values after abandonment.
The branch is staged in standalone; the native predicates come from Ghidra.

##### Release during the CounterAttack launch

Linux `Run_Act5Scene2` (`0x0814d700`) assigns CounterAttack, then makes
three direct launch calls through `0x0814d5d0` before scheduling scenes 5
and 6. A twentieth positive infection queues scene 7 from inside the direct
call, so it takes an earlier insertion ID than either successor. An
overdue scene 5 can still run before the victory on the scheduler's second
pass. `Run_Act5Scene7` (`0x08150370`) asks the settlement helper for
objective 9 and ends the game even when that assignment is absent.
Ghidra revision `1792877132011:0c9fe5fc:3`.

A windowed macOS 1.6.9 probe staged 19 tracked computers and a scheduled
launch in a private save. After reopening, it restricted the target pool
to one clean computer. With Revelation 5.0 and Faith 1.0, the first
scheduler pass consumed seven draws and queued a ten-second release,
a scene 5 deadline one minute overdue, and a ten-minute raid. The
second pass consumed one draw, skipped the positive target and queued
a one-minute repeat. The infection list and all three deadlines survived
reload. The release held at equality and ended the game one second
later. Before saving the ending, the probe confirmed that CounterAttack,
the balance, the completion mask and the other deadlines were intact.
The terminal reload retained the ending and the ARC marker. The probe
invoked the one-pass scheduler at `0x1001427f0` separately for each pass.
Ghidra macOS revision `1792887617858:aebc3458:3`.

`campaign-startup-contract` exercises the same launch through a generated
standalone world. It checks both Linux-style passes in one update, the
release's earlier insertion ID, and the saved outcome before and after
the victory deadline.

#### Release during timed transmission

On windowed macOS 1.6.9, the debugger reopened private saves with either 18
or 19 tracked hosts, including the running source. Both spread masks could
select only one clean target. At 180 seconds, `Computer::Update` at
`0x1000dadf0` kept the source running and performed no transmission. At
181 seconds, the wrapper at `0x100125b70` infected the target on the first
attempt. The second call skipped the now-infected target. The source then
stopped, formatted its file bank and left the tracked list.

Starting from 19, the append at `0x100125ed0` reached 20 before the
removal. Release at `0x100129da0` set the flag and queued one scene 7
deadline ten seconds later. Starting from 18 produced neither effect.
Both saves retained the same number of tracked hosts they began with,
with the target in place of the source, one additional attempt and no
changes to unrelated deadlines. The shutdown and release state survived
another reopen. Ghidra revision `1792887617858:aebc3458:3`.

`campaign-startup-contract` checks the same boundary through the live
computer sweep and save path using a generated standalone world. The
retail debugger invoked the computer update directly.

#### Two timed shutdowns in one computer sweep

In macOS Ghidra revision `1792887617858:aebc3458:3`, the computer tree
sweep at `0x10000b9a0` calls each object's update with an array captured
at entry. The timed branch of `Computer::Update` at `0x1000dadf0`
selects both targets before stopping the source and clearing its banks.
The selector at `0x10013a140` builds a fresh eligible pool for each draw
and tests the current running flag. Linux x86 has the same order in
`UpdateBTree` (`0x08058860`), `Computer::Update` (`0x08109de0`) and
`GetRandomComputer` (`0x0815a0d0`), revision `1792877132011:0c9fe5fc:3`.

A windowed macOS 1.6.9 replay staged two tracked sources and one clean
receiver in computer visit order. All three were eligible for both
target masks. Other computers were held offline during the two sweeps
and restored to their earlier running flags before the final save.

At 180 seconds both sources stayed running and only the ordinary
activity gates drew. At 181 seconds, seed 202 chose already positive
targets from pools of three for the first source. The second source
drew from pools of two after the first stopped. It reached the clean
receiver once. Four selection draws and four ordinary activity gates
ran in total. Both stop states, empty file banks, the receiver's dated
1.5 version and the single attempt increment survived reopening. The
pending event list stayed in order.

The standalone startup checks stage the same boundary with portable seed 8.
The second source reaches the clean receiver only after the first source
is excluded. The check verifies the exact RNG
state, formatted files, cleared logs, one tracked target, the pending
queue and the saved result through the live world command.

#### Transmission fallback during a computer sweep

Linux `GetRandomComputer` at `0x0815a0d0` resolves each indexed
name through the first exact computer lookup. With no eligible entry it
calls `GenerateComputer` at `0x0815a050` and returns the new object
directly. Masks 2 and 6 both dispatch the Internal Services constructor.
`Computer::Update` starts a new selection for each mask, then transmits
to both returned addresses in order. The sweep visits the object array
captured at entry. Ghidra revision `1792877132011:0c9fe5fc:3`.

A windowed macOS 1.6.9 run loaded a private seed-7 save and held all
computers except one expired source offline. The debugger made the
source ineligible for targeting and ran the computer sweep at
`0x10000b9a0`. Both lookups at `0x10013a140` created an Internal Services
computer. Each new address shared a name with an older, ineligible entry
and received the source version and date. The source stopped and left the
tracked list. Both births, the two attempt increments and the ordered
pending events survived reopening. Of the 423 captured draws, the only
ambient gate at the `Computer::Update` call sites was the source's log
draw at return address `0x1000db088`, at the end of the sweep. The
debugger staged the eligibility and time. Ghidra revision
`1792887617858:aebc3458:3`.

The standalone startup check supplies one eligible company and runs both
name cases. An older ineligible entry with the same name forces a second
birth. A unique first birth is eligible for the second lookup and takes
only one infection. In both cases it verifies the constructor and
transmission effects, the source's final log draw with no ambient draw
from the births, and save round-trip.

##### New location in a shutdown log

Linux `Computer::Update` at `0x08109de0` draws the source for its final
ambient log after transmission and local log clearing.
`GetRandomLocation` at `0x08154e50` builds a new address index for
that draw. Ghidra revision `1792877132011:0c9fe5fc:3`.

A windowed macOS 1.6.9 replay staged the two-birth fallback case above.
The debugger forced the source computer's ambient log gate at
`0x1000db088` and selected one newborn's position at `0x100139ad5`.
The native location draw used bound 405, up from 403 before the births.
The stopped machine saved matching visible and original rows at slot
zero with the newborn address. Reload preserved both rows, both births
and the pending schedule. Ghidra revision `1792887617858:aebc3458:3`.

The standalone `session-startup-contract` uses portable seed 21223
to take the scaled log branch. It checks the source drawn from the expanded
location index, the paired log on the stopped machine, the RNG state
and the saved copy.

<a id="local-faith-task"></a>
In pinned Linux revision `1792877132011:57ded7a6:28`, the `Faith` arm of
`TaskManager::RunSoftware` `0x080dbd50` assigns vtable `0x081a2608`, saves the
installed file version and registers a task. Its creation and show callbacks
at `0x080c0610` and `0x080c0630` return immediately. The visibility callback
at `0x080c0640` returns zero.

`Faith::Tick` `0x080c06c0` looks up `Revelation` through
`SvbGetTask(char*)` `0x0817bbe0`, which returns the first byte-exact name
match in task-list order. It plays `sounds/faith.wav` on each visit, before
checking the lookup. An absent task produces a local status message and
retires Faith. If Faith's version at `+0x14` is lower than Revelation's,
the function returns with both tasks active. Otherwise it removes the
Revelation interface, retires both tasks and shows a purge message. The
predicate uses the task versions and the operation ends at the task registry.

The [standalone task](../content/tasks.md#local-faith-executable) maps this
predicate to the selected `tasks.faith` export. Desktop publishes the cue
and a catalog-backed result after CPU work. The hardware fixture covers
absent, older and equal versions, duplicate Revelation tasks, the cancelled
reset, and a replacement provider with a different version threshold.

##### Faith purge during a CPU cycle

Linux Ghidra revision `1792877132011:0c9fe5fc:3` shows
`SvbCycle` (`0x0817b060`) calling each tick at a live list index.
`Faith::Tick` (`0x080c06c0`) removes the first local Revelation task
and then itself. `SvbRemoveTask` (`0x0817b860`) removes the row and
redistributes CPU priority before returning. If the two removals shift a
later task behind the current index, that task waits until the next cycle.

A headless probe of the pinned Linux x86 build registers Revelation 2.5,
Faith and a work counter, in that order, through `SvbRegisterTask` at
`0x0817bd00`. The probe runs the compiled cycle, tick and removal
routines with a fixed clock before Revelation's reset deadline. It records
audio and dialog calls and keeps the interfaces hidden.

With Faith 2.5, the first cycle retires both programs and requests one
Faith cue and one purge notice. The surviving counter receives no
work during that cycle and receives all 1,024 units on the next cycle.
With Faith 1.0 and the same Revelation version, all three tasks remain
registered and the counter receives work during the first cycle. With
Revelation absent, Faith issues one notice and retires. The counter
again waits until the next cycle.

Desktop services Faith and Revelation work at the end of each task's turn,
before the registry reads the next index. The focused
`hardware-market-page-contract` check verifies the skipped cycle and
resumed work for both the default and replacement Faith rules.

<a id="campaign-endings"></a>
`PlotGenerator::Disinfected` at `0x0814e8a0` can complete an objective,
call `Game::WinCode` and schedule a later scene. `WinCode` at `0x0805aa70`
stores the description and optional code suffix independently of game-over.
`Run_Act5Scene7` at `0x08150370` sets the win-screen flag at
`PlotGenerator+0x26c`, settles its objective and calls both `WinCode` and
`GameOver`. `Run_Act5Scene6` at `0x0814a300` sets the other ending flags.
Its negative faction branch calls `GameOver`. Its positive faction branch
sends mail and returns.

`Game::GameOver` at `0x0805b5d0` sets the game state to -1 and evaluates
the obituary with the supplied reason. `App::Update` at `0x0804dad0`
stops time and checks Player disavowal and the special obituary flags
first. It then checks the release flag at `World+0x2d0` before the
deadline flag at `+0x2d1`. `MainMenu::RunScreen` at `0x080ec430` maps
screen 11 to `RevelationWonInterface` and 12 to `RevelationLostInterface`.
`Revelation_ReleaseUncontrolled` at `0x081450b0` sets the release flag
as it queues scene 7 ten seconds ahead. If the ARC deadline ends the
session first, screen 11 opens while the obituary still has scene 6's
reason and objective 9 remains unsettled.
Both update handlers (`0x080f1ca0` and `0x080f18f0`) start the narrative
when `time()` strictly exceeds the captured second plus four.
`EclRegisterCaptionChange` at `0x08178780` sets its duration to 50 ms
times the caption's byte count. The handlers recapture the second at
reveal start and register Return when the same gate passes again.
These reads were confirmed in the pinned Linux program at revision
`1792877132011:57ded7a6:28`.

Standalone uses the same two gates on its SDL presentation clock.
Both ARC outcomes use the shared interstitial layout and their own
catalog messages. Frontend checks the release flag when scene 6 supplies
the ARC deadline reason. The [terminal fixture](../../tests/seizure_ending.cpp)
checks both bundled scenes, the overlap with scene 7 still pending, and a
selected custom ending. It covers blank start, authored text, delayed
Return, rejected saves and frozen report reopening.
[Selected endings](../content/sessions.md#selected-campaign-endings)

#### macOS GrandTour handoff and defeat

Windowed retail macOS 1.6.9 (`/macOS/Uplink`, revision
`1792887617858:2b0e7620:3`) reopened a private copy of the
[Act 5 checkpoint](#macos-unaligned-act-4-handoff). The probe set the faction
to ARC and left 3 Gq of empty gateway memory. Act 5 scene 2
(`0x1001217e0`) published Tracker 1.0 before Revelation 3.0 through
`0x10013dfd0`. Both 3 Gq attachments remained queued in mail. Gateway
placement (`0x1000dfe60`) succeeded for Tracker and failed for Revelation.
The scene still assigned GrandTour at difficulty 20 for 50,000 credits,
selected speed 1 and queued scenes 5 and 6 for three and 15 minutes later.

The probe then advanced the clock just past each deadline. Four scene 5
dispatches (`0x1001221d0`) each queued another tick three minutes later
with an empty infection list. Scene 6 (`0x1001225b0`) set plot bytes
`+0x289` and `+0x28a` to 1 and called `GameOver` (`0x100010f90`).
The game entered speed -1 with the ARC defeat reason saved to the obituary.

Saving and reloading through `App` (`0x1000024d0` and `0x100002020`)
reopened menu screen 5 with speed 0 and the same reason. The native
terminal save and load routines (`0x1000114f0` and `0x1000112b0`) handle
the obituary and game metadata and skip live world state at saved speed -1.
A replay of the bundled Lua scene rule with the captured inputs matched
both attachments, the assignment, the six scheduled events and the defeat
request.

##### GrandTour with fragmented gateway memory

Linux x86 `Player::GiveMessage` at `0x081661d0` queues the message
and passes a copy of its Data to the Player's own bank at `+0x2b8`.
`DataBank::PutData` at `0x08112540` calls `FindValidPlacement`
at `0x08111b80`, which tests starting slots in ascending order.
Ghidra revision `1792877132011:0c9fe5fc:3`. The macOS handler at
`0x10013dfd0` uses the Player bank at `+0x350` and calls the
first-fit routine at `0x1000dfe60`.

A windowed macOS 1.6.9 probe reopened two private copies of the
seed-123456 first save with staged gateway memory and ARC alignment.
Both banks had 6 Gq free. The launch at `0x1001217e0` added the two
3 Gq messages in Tracker then Revelation order.

| Free runs | Installed programs |
| --- | --- |
| 2, 2 and 2 Gq | Neither program fit |
| 3 and 3 Gq | Tracker at offset 3, Revelation at offset 9 |

Both launches added GrandTour and kept the same outbreak and defeat
deadlines. Neither launch drew from the random stream. Reload
retained the installed files, message rows and deadlines. The native
inbox dropped the attached Data on load. The standalone
`campaign-startup-contract` exercises both placements and its own
save format, which retains the attachments. The retail probe staged
memory and dispatched the scene through the debugger.

##### Linux GrandTour launch with fragmented gateway memory

The pinned GOG Linux x86 executable (`/Linux/uplink.bin.x86`, SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`,
Ghidra revision `1792877132011:0c9fe5fc:15`) ran Act 5 scene 2
(`PlotGenerator::Run_Act5Scene2`, `0x0814d700`) on a staged ARC branch at
2010-06-04 16:00:20 with Faith 6.75 and Revelation 2.5. The harness supplied
the world and contact lookups and recorded inbox, mission and scheduler
insertions. The native message delivery and gateway routines ran in both of
the 6 Gq layouts above. The three 2 Gq runs fit neither program. The two
3 Gq runs placed Tracker at offset 3 and Revelation at offset 9.

In both layouts, mail from `internal@ARC.net` carried `Revelation_Tracker`
1.0 before `Revelation` 2.5. GrandTour (objective 9) used the same contact,
difficulty 20 and payment of 50,000 credits. The launch set speed 1 and
queued scene 5 at 15:59:20, one minute before the held clock, and scene 6 at
16:15:20. No random draws occurred. The probe ended after scene 2 returned,
before the scheduler could dispatch the overdue scene.

The standalone session ran the bundled scene with the same inputs. Its
attachment records, gateway offsets, assignment and queue matched the
Linux trace. Both standalone profiles retained these results and speed 1
when reopened in fresh processes. The windowed macOS probe above covers
retail profile reload for the fragmented gateways.

##### Linux GrandTour launch through ARC defeat

The pinned Linux x86 replay continued from the split-33 launch above
with an empty infection list. It ran the compiled scheduler
`EventScheduler::Update` at `0x08169ce0`. Standalone reopened the launch
save and used its world update and checked terminal publication. The
native fixture stages the campaign queue, bank balance and UI dependencies.

Both dispatched the overdue scene 5 at 16:00:20 on 4 June 2010 and
scheduled its successor for 16:01:20. All 15 scene 5 callbacks matched their
dispatch times and successors. Each successor was due one minute after
dispatch. Neither scheduler ran scene 6 at its 16:15:20 deadline. Both
ran it at 16:15:21 and entered the ARC defeat terminal. They armed the
recovery and outbreak-stop flags and issued no GrandTour award.

The compiled `Game::GameOver` at `0x0805b5d0` evaluated the native
obituary. `Game::Save` at `0x0805acd0` wrote the terminal payload through
the fixture's file adapter. In a fresh headless process, the compiled
`Game::LoadGame` at `0x0805b270` read that payload and restored the
original defeat reason, 2,100 credits and an empty objective mask. A
fresh standalone process took the terminal report path and reopened the
catalog reason and the same balance and objective mask. The standalone
save preserved the unfinished GrandTour assignment.

##### Linux GrandTour launch through ARC victory

Both builds started at the same split-33 GrandTour launch and ran its
first overdue outbreak tick at 16:00:20. With the clock held there,
the pinned Linux x86 fixture called `PlotGenerator::RunRevelation`
at `0x0814d5d0` on 20 distinct clean game computers. Standalone
reopened the launch save and ran the selected plot-program rule on the
same computers using the issued Revelation 2.5. The native fixture
stages the location and computer lookups and records the release task
request at the UI boundary.

All 20 appended addresses matched in order. The first 19 left the
release flag clear. The twentieth set it, requested the release task
and queued scene 7 for 16:00:30. Standalone saved and reopened that
pending release. Both schedulers left the event queued at equality and
dispatched it at 16:00:31, leaving the original defeat deadline queued.

Scene 7 ran the compiled settlement at `0x0814e6d0` in the Linux
replay. The native bank and rating adapters recorded a single payment
of 50,000 credits, +20 Uplink and -20 Neuromancer. Standalone applied
the same payment and score changes. Both removed the assignment and
set objective 9. Fresh processes reopened the terminal reports with
52,100 credits, objective 9 and the ARC victory prefix. The native file
adapter captured the compiled `Game::Save` payload and passed it to
`Game::LoadGame` in the reopening process.

#### Infiltration expiry at the ARC launch deadline

A read-only replay of the pinned GOG Linux x86 game placed the Infiltration
board expiry (4/15) and ARC launch (5/2) at the same deadline with Faith and
Revelation both at 2.5. It wrote and reopened the queue through the native
scheduler codec before dispatch. The scheduler held both events at equality
and ran them in insertion order one second later.

| Saved order | Faith when ARC launches | First outbreak after dispatch | Final phase |
| --- | ---: | ---: | --- |
| Expiry, launch | 4.5 | 60 seconds | 5/2 |
| Launch, expiry | 2.5 | 180 seconds | 4/15 |

Both orders removed the Infiltration offer, set its resolution flag and
finished with Faith at 4.5. Expiry consumed the sole draw and queued the
research bulletin. The launch handed off Tracker and Revelation in that
order, issued GrandTour and kept the 15-minute defeat deadline. The
unrelated later event stayed queued. Reopening the original game's plot
and scheduler records retained the resulting phase, Faith, resolution
flag and ordered deadlines.

The standalone `campaign-startup-contract` issues an Infiltration board
offer and saves both orders before dispatching them through the world
update. It checks the exact outbreak deadline, attachment order, unchanged
balance and awards, and the resulting schedule after reopening each profile.

#### Tied ARC endings

In the pinned GOG Linux x86 program at revision
`1792877132011:0c9fe5fc:3`, `EventScheduler::UpdateProcessEvents`
(`0x08169b70`) detaches the strictly due prefix and calls every detached
event in queue order. `Game::GameOver` (`0x0805b5d0`) writes the reason
and evaluates the obituary on each call, including when an earlier
callback already set state -1. Scene 6 (`0x0814a300`) sets the deadline
and recovery flags. Scene 7 (`0x08150370`) settles objective 9 and
records the ARC win independently of the obituary.

A windowed macOS 1.6.9 probe made two private branches from the captured
first save. It set ARC faction, ran scene 2 to issue GrandTour, and
staged both terminal scenes with the release flag set. The controlled
deadline preceded the existing queue so only the two staged events
became due. The native scheduler (`0x1001427f0`) left both events queued
at equality and ran them in insertion order one game second later.
Scene 6 (`0x1001225b0`) and scene 7 (`0x100122670`) both called
`GameOver` (`0x100010f90`).

| Insertion order | Last live phase | Obituary reason after reload |
| --- | --- | --- |
| 6, 7 | 5.7 | Revelation victory |
| 7, 6 | 5.6 | ARC defeat |

Both runs withdrew the GrandTour assignment, paid 50,000 credits once,
set objective 9's completion bit and left the release, deadline and
recovery flags set. Both terminal saves retained the ARC win suffix and
reopened at speed 0. The Linux interstitial dispatch described above
prioritizes the release flag over the deadline flag.

The [standalone ending fixture](../../tests/seizure_ending.cpp) stages
both orders through Frontend. It checks the saved reason, single
payment, frozen phase, victory record, consumed events, assignment
retirement and victory caption.
[Selected endings](../content/sessions.md#selected-campaign-endings)

##### Tied endings from launch and infection

In Ghidra, the ARC branch of scene 2 queues defeat 15 game minutes
after launch on Linux (`0x0814d700`) and macOS (`0x1001217e0`).
The twentieth tracked infection calls the release routine, which queues
victory ten seconds later (Linux `0x081451b0` and `0x081450b0`,
macOS `0x100125ed0` and `0x100129da0`). Revisions
`1792877132011:0c9fe5fc:3` and `1792887617858:aebc3458:3`.

A windowed macOS 1.6.9 run used a copied profile with Revelation 3.0 and
Faith 1.0. The debugger set the clock and dispatched the ARC launch at
12:00:00. The two recurring outbreak callbacks ran at 12:05:01 and
12:10:02, and the next remained due at 12:15:02. At 12:14:50 the probe
staged 19 tracked hosts and invoked the native infection function
(`0x100125d50`) on one clean host. The launch and the infection generated
the two 12:15:00 deadlines in defeat-then-victory order.

The pending save reopened with both deadlines in order. At 12:15:00
neither fired. At 12:15:01 both ran, the outbreak callback remained
pending, and GrandTour paid 50,000 credits once. The terminal save
reopened with the Revelation victory reason, the ARC win marker and
speed 0. The standalone `campaign-startup-contract` runs the issued
executable through the plot program entry and checks the deadlines,
persistent queue order, settlement and frozen ending. The manually queued
check above covers the reverse insertion order.

###### Linux continuation with tied ARC deadlines

The pinned Linux x86 replay and standalone used the same split-33 launch.
All 15 outbreak ticks and their successor dates matched. Both held
the game clock at 16:15:10 on 4 June 2010 and tracked the same 20
clean targets with the issued Revelation. The last append queued
victory at 16:15:20, the original defeat deadline. The queue kept
scene 6 before scene 7 and the next outbreak due at 16:15:34.

The native fixture wrote the pending queue with
`EventScheduler::Save` at `0x08169d40` and read it into an empty queue
through `EventScheduler::Load` at `0x08169d90`. A separate headless
process also read the same scheduler payload and verified the order.
Standalone saved and reopened its pending world through its normal
session path.

Both schedulers kept the tied entries at exactly 16:15:20 and ran
defeat then victory at 16:15:21. The native trace recorded both
obituary reasons in that order. The standalone check records both candidate
reports by dispatch scene at the same game date, before the final report is
published. Both builds kept the recovery gate
and the later outbreak, removed GrandTour, and recorded a single
50,000-credit award with +20 Uplink, -20 Neuromancer and objective 9.
Fresh processes reopened both terminal reports with the victory reason,
52,100 credits and the ARC prefix.

#### Paired ARC launches

The Linux branch at `0x0814d700` and macOS branch at `0x1001217e0`
send both programs and append an assignment on each ARC dispatch. Neither
checks for an earlier assignment. In the macOS program at revision
`1792887617858:2b0e7620:81`, the Player's mail handler `0x10013dfd0`
appends each message via `0x1000d0070` and `0x10013c300` before trying
to copy the file to the gateway.

A windowed macOS 1.6.9 check drove the retail scheduler from the saved
[paired Act 4 route](#repeated-leader-and-infiltration-offers). The probe set
the faction to ARC, staged a second scene 2 event 30 seconds after the
first and left 9 Gq of gateway memory. At each equal-date tick the event
stayed queued. One second later it appended GrandTour and two consecutive
messages carrying the tracker and payload. Three files fit. The second
payload stayed attached until the next save and reload. Both reloads
retained the messages and installed files, but stripped Data from the
inbox. Linux serializes the same message fields without attached Data.
[Retail message storage](file-banks.md#native-persistence-and-current-gaps).

Each dispatch added its own scene 5 and scene 6 events. The first scene
6 ended the live session with both assignments still present and the
second deadline pending. Retail reopened the terminal report at speed 0.

The bundled `world.plot-scene` rule uses
`assign_repeatable_special_for_player` with the existing
`org.hackerelite.base:plot.revelation-launch.*` catalog entries. The
standalone campaign check asserts both launches, the order of each appended
mail pair, three installed files and both deadline pairs. It reopens the
first defeat through the terminal report path. Standalone saves preserve
mail attachments and freeze the pending queue with the terminal report.

<a id="campaign-victory"></a>
`Disinfected` at `0x0814e8a0` removes the host from the infection list.
When the list is empty, the ending gate at `PlotGenerator+0x26e` is set,
the faction is +1, and objective 4 is unfinished, it mails the Player and
completes the objective. It records the win through `WinCode` and schedules
Act 5 scene 3 after three hours. This path leaves the session running.
`Run_Act5Scene7` at `0x08150370` calls both `WinCode` and `GameOver`.

`Game::WinCode` at `0x0805aa70` replaces the description at `Game+0x28`
and optional code suffix at `+0x2c`. `Game::Save` at `0x0805acd0` and
`Game::Load` at `0x0805af20` serialize those strings and the eligibility
flag at `+0x24` independently of the obituary. `GetWinningCode` at
`0x0805a680` constructs the original code using that flag and the suffix.
`GetWinningCodeDesc` at `0x0805a880` reads the description separately.
There are no internal call sites for the two getters in the inspected Linux
program at revision `1792877132011:57ded7a6:3`.

`Game::WinCode` compares the saved version string at `+0x20` to `SAV58`
and sets the eligibility latch for current saves. `Game::NewGame`
`0x0805b6f0` sets `SAV62` and writes four draws in 1..254 to the mask
at `+0x30` in increasing byte order. The getter returns an empty string if
the latch is clear.

For an eligible result, the getter appends four mask bytes XORed with
`UPLI` to the suffix. It then appends four check bytes. Check byte `i`
starts at offset `i`, visits the earlier bytes with strides 1, 2, then 4
repeatedly, and XORs each sampled byte shifted right by `i`. Traversal
stops at the destination check byte. It can therefore sample checks
already computed. The getter leaves the suffix verbatim at the start
and maps each nibble of the appended eight bytes to `A` through `P`,
high nibble first.

The Linux x86 disassembly at revision `1792877132011:57ded7a6:15` and
read-only Ghidra emulation agree. With mask `0x78563412`, the emulated
getter returned `ARCEHGEBKDBFEDKAHAC`, `ARUEHGEBKDBFEDBACAC` and
`EHGEBKDBBCDGAHAE` for `ARC`, `ARU` and an absent suffix. The
emulator supplied synthetic object fields and stubs for allocation,
deallocation and string length. The encoding instructions ran from
the original binary.

The standalone [opening rule](session-start-date.md#native-world-warm-up)
produces mask `0x524ce84b` for portable seed 99. XOR with the four
native key bytes gives a payload containing zero and a high-bit byte.
Read-only Ghidra emulation at `0x0805a680` with this mask and the ARC
suffix returned `ARCBOLIAABLANFEBHBH`. The GrandTour ending fixture
takes the mask from `createOpeningSession`, stages it in the campaign
checkpoint, then saves and logs back in. The terminal save retains
the emulated code after the GrandTour award. This check uses the
fixture's scheduled ending and ordinary login flow.

<a id="grandtour-winning-code-after-native-reload"></a>
A second [Linux GrandTour victory replay](#linux-grandtour-launch-through-arc-victory)
used the same seed-99 mask with a current `SAV62` version marker. After the
twentieth tracked computer, the compiled release callback settled GrandTour
and recorded the ARC win. The original getters read the full code and
description before `Game::Save`. A fresh emulator started with a different
mask, loaded the terminal payload through `Game::LoadGame`, and recovered the
seed-99 mask, eligibility flag and ARC suffix. The compiled getters returned
the same 19-character code and the same victory description. The frozen
report retained 52,100 credits and objective 9. The fixture supplied the mask
and used an in-memory adapter for the native save stream.

The standalone `seizure-ending-contract` on macOS verifies the same full code
in the saved GrandTour result with the mask from its seed-99 opening.

Standalone uses the presence of the full-opening mask for eligibility
and saves the derived code with the victory. Existing authored codes
are restored verbatim. No code display was found in the pinned binary.
The fixtures cover both faction outcomes, a replacement provider with
an empty suffix, and the unknown-mask save path.
[Victory and recovery contract](../content/sessions.md#campaign-victory)

<a id="campaign-recovery-reward"></a>
Both PlotGenerator constructors (`0x081515d0` and `0x08151790`) clear
`PlotGenerator+0x26e`. `Run_Act5Scene6` (`0x0814a300`) sets both that
byte and the pending outbreak-stop byte at `+0x26d` before branching on
faction. Faction -1 invokes `GameOver` because the Player worked for ARC.
Faction +1 sends mail about the raid and the need to contain the ongoing
outbreak. Save (`0x08144340`) and Load (`0x081446f0`) store the gate as a
single byte.

`Disinfected` at `0x0814e8a0` removes matching infected hosts first.
Its reward path checks that the list is empty, the gate byte is set, the
faction is +1 and objective 4 is still clear in the completion mask.
`PlayerCompletesSpecialMission` at `0x0814e6d0` locates the assigned
mission, pays its recorded amount, applies both score changes, removes the
assignment and sets the completion bit. An absent assignment causes the
settlement helper to return without changing those values. The enclosing
recovery path sends mail before settlement, then records the `ARU` win
prefix and schedules scene 3 after three hours. Native
`Computer::Update` `0x08109de0` also calls `Disinfected` after timed
shutdown. `Computer::CheckForSecurityBreaches` `0x0810aec0` invokes
`DisinfectRevelation` from offline recovery. These reads used the pinned
Linux program at revision `1792877132011:57ded7a6:15`.

The base Lua scene stores the flags and chooses the faction outcome. The
selected recovery uses the same award operations as scenes and replies,
with the recovery notice published before any rating notices. The console
fixture starts at the CounterAttack launch with one eligible computer. It
reopens the issued assignment and signs in to the File Server with its
saved grant. File Copier takes the issued Faith executable through gateway
memory to the infected target and preserves both source copies. The
fixture purges each early infection without a reward, reopens the armed
gate after the first ten-minute deadline, and clears the last infection to
earn the award. A copy of the reopened world also exercises settlement
through the computer activity sweep at 181 seconds while the stopped host
still stores its infection version and date. That branch uses ARC as the saved
contact to check the negative Neuromancer change. The
[paired-raid check](#paired-counterattack-raids-and-recovery) then follows
the surviving outbreak and the saved containment report.
A separate case reopens the frozen ARC defeat.
The replacement fixture exercises the ordered notice host and checks contact
lookup before and after settlement. Other recovery fixtures omit the feature.
[Gate and settlement hosts](../content/sessions.md#campaign-recovery-rewards)

#### macOS CounterAttack handoff and recovery

Windowed retail macOS 1.6.9 (`/macOS/Uplink`, revision
`1792887617858:2b0e7620:3`) loaded a private copy of the
[Act 5 checkpoint](#macos-unaligned-act-4-handoff) with the faction set to
Arunmor. Scene 2 (`0x1001217e0`) called the CounterAttack factory
(`0x100129830`). The factory cleared the existing File Server bank,
placed Tracker 1.0 and the saved Faith 2.2 in that order, and granted
the assignment at difficulty 20 for 50,000 credits. The four login suffix
draws at `0x100129945` through `0x10012996e` became characters in draw order
on macOS. The Linux factory at `0x08147850` and the base Lua rule use the
reverse order.

Scene 2 selected speed 1, seeded three clean targets with Revelation 3.0,
and queued scene 5 after two minutes and scene 6 after ten. The probe
advanced the clock one second past each deadline. Four scene 5 dispatches
(`0x1001221d0`) each made one additional seeding attempt and queued the
next tick two minutes later. Scene 6 (`0x1001225b0`) published the raid
notice and set both the stop flag and recovery gate. Reload kept both
flags, the assignment and the 23 tracked infections.

The probe invoked native disinfection (`0x1000d9aa0`) on the tracked
hosts. Only the last call reached the reward path in `0x100129eb0`
and settled objective 4. The completed objective, victory mail and `ARU`
win prefix survived reload. The assignment stayed cleared.
The last pending scene 5 consumed the stop flag without a seeding attempt
or another tick. Scene 3 remained queued three hours after settlement.
This probe checked native campaign state with debugger-driven disinfection.
The standalone Console fixture above covers the player-operated route.

The generated-first-save campaign check continues the earned Arunmor route
from the [Act 5 warning](#macos-infiltration-issue-and-settlement). It advances
through the saved outbreak and raid deadlines and reopens with recovery armed.
The saved delivery grant opens the File Server and File Copier downloads its
Faith 2.0. The test uses fixture credentials and bypass equipment to reach
each infected Internal Services computer or mainframe. Console retries Faith
when it fails against Revelation 3.0. The clock stays fixed during the
cleanup commands. The last infection earns the 50,000-credit award and
queues containment. The earned mask `0x3882485c` produces
`ARUAJBIMOHBBKAPCEAM`, also returned by Ghidra emulation of the pinned Linux
code generator at `0x0805a680`. The save reopens with its playable victory
and retains the award and code through containment and all three Act 6 reports.

##### Arunmor winning code after native reload

The macOS 1.6.9 recovery callback at `0x100129eb0` calls the code setter
at `0x100011770` with the Arunmor result. The eligibility, description and
full code getters are at `0x100011830`, `0x100011840` and `0x100011890`.
The code getter uses the saved mask at `Game+0x60`. These addresses refer
to `/macOS/Uplink`, Ghidra revision `1792887617858:aebc3458:3`.

Replay `route-3kpws7cm` used three processes and private copies of a seed-7
first save. The probe supplied the faction, program versions and mask
`0x78563412`. It created the Arunmor File Server through the native
factory, ran the launch, and dispatched the outbreak ticks and raid through
the native queue. After opening the armed save in a second process, it called
native disinfection on the seven tracked computers. Only the last call
completed objective 4. The award brought the balance from 3,000 to 53,000
credits and the scores from 1/0 to 21/20. The code was
`ARUEHGEBKDBFEDBACAC` and the description was
“Completed the storyline with Arunmor”.

The original profile writer at `0x1000024d0` saved that live result. A third
process opened it through the profile loader at `0x100002020`. The getters
returned the same code and description, with normal clock speed and no
obituary. The save retained the award, cleared assignment, recovery notice
and containment deadline. The reopened campaign consumed the pending stop
flag and dispatched scene 3 at its saved deadline plus one second. The code
and award held. This replay uses staged campaign inputs and direct native
disinfection calls. The standalone `console-page-contract` exercises the
player-operated cleanup and reopens the award and identical full code with
the same mask.

##### CounterAttack cleanup through the native Console

Replay `route-4ldxp4g8` reopened the armed save from the
[winning-code replay](#arunmor-winning-code-after-native-reload).
The probe cleared the first six computers through native disinfection.
For the last computer, it copied the issued Faith 2.2 from the Arunmor
delivery bank, staged a relay connection and opened Console in USR.
The original RUN handler (`0x10004f130`) accepted the executable and
queued one continuation with a 1,000 ms delay. The probe completed
captions and called the original Console update (`0x1000512d0`) against
the live timer while keeping the campaign clock fixed. The continuation
called Faith at `0x100125e00`. The Ghidra revision was
`1792887617858:aebc3458:3`.

The first two attempts reported failure, left Revelation at 3.0 and kept
the 3,000-credit balance. The third printed “Success” and “Revelation has
been purged” in order. The connection stayed open, the source and copied
executable remained in their banks, and the final purge settled objective 4
and queued the three-hour containment deadline. A fresh process reopened
the clean computer and Faith copy, the 53,000-credit balance and the same
full winning code. The standalone `console-page-contract` uses File Copier
and Console to verify the saved outcome and checks the authored English
captions for both Faith results.

##### CounterAttack with Faith 0.0

Replay `replay-vxz4k06g` used the pinned GOG Linux x86 executable with the
Arunmor faction, Revelation 3.0 and Faith 0.0. With the named delivery server
available, `GenerateMission_CounterAttack` at `0x08147850` passed the zero
version to `Data::SetDetails` at `0x08111960`. The native placement at
`0x08112540` stored Tracker 1.0 and Faith 0.0 at slots 0 and 3. The replay
adapted the named computer lookup, allocation and empty-bank setup. It
stopped the factory at its first account-name draw.

A separate pass dispatched the scene at `0x0816dc00` with a staged successful
mission result. `Run_Act5Scene2` at `0x0814d700` retired objectives 1, 2, 3, 6,
7 and 8, requested the assignment and normal speed, then made three in-game
launch attempts. Scene 5 was scheduled at the launch date and scene 6 ten
minutes later. The standalone `console-page-contract` checks the issued files,
assignment and deadlines after the launch and after reopening the profile.

Replay `replay-j768po5_` entered the compiled remote `run faith` command at
`0x08090990` with a staged copy of the issued Faith 0.0 and one tracked
Revelation 3.0 infection. It adapted the screen and location lookup, random
source and list storage. `RunFaith` at `0x0814e030` used one bound-100 draw
per command. A roll of 34 kept the infection and queued the two failure
lines. A roll of 33 removed the tracked row before clearing the version and
queued the two success lines. The recovery gate was closed in both cases.

The standalone check uses the granted in-game login after reopening the
launch, copies the issued file through the gateway to the target and runs
it from the Console page. It checks both rolls, visible results, the saved
RNG state and the retained assignment across reopening after each command.

##### CounterAttack with a missing delivery server

Ghidra's Linux x86 functions `Run_Act5Scene2` at `0x0814d700` and
`GenerateMission_CounterAttack` at `0x08147850` confirm the two failure
sites at revision `1792877132011:0c9fe5fc:3`. The factory reports the missing
named computer and returns null. The caller reports that null result and
returns before setting normal speed, seeding infections or queuing events.

A windowed macOS 1.6.9 probe staged the Arunmor faction and two saved
Act 5 scene 2 deadlines one second apart. The private seed-123456 first
save had no Arunmor File Server. The probe assigned objectives 1, 2, 3,
6, 7 and 8 plus a second copy of 8. At the first deadline equality all
assignments remained. The first dispatch retired one of each of the six
objectives and left the later copy of 8. The second dispatch, after reload,
retired that copy. The onboarding assignment survived both.

Each dispatch committed phase 5.2 and appended two compatibility messages
at the processing date. The message body identified the factory first
and the caller second by their source locations. Both calls use the native
notice helper `0x10012a540`. The balance, scores, completion mask, clock
speed, infection count, computer count and traced RNG cursor held across
dispatch. The unrelated scheduled events retained their order and dates.
Reload preserved the mission removals, notices and pending events.

The [standalone console check](../../tests/console_page.cpp) covers the
same staged launch and saved continuation. Its two notices use the
existing shared compatibility catalog entry.

##### CounterAttack with an undersized delivery bank

The Linux x86 `GenerateMission_CounterAttack` at `0x08147850` calls
`DataBank::Format` at `0x08112ca0`, then calls `DataBank::PutData` at
`0x08112540` for Tracker and Faith in that order. It ignores both placement
results and continues to create the RecordBank account and mission. The
Ghidra revision was `1792877132011:0c9fe5fc:3`.

A debugger-staged, windowed macOS 1.6.9 probe reopened three saved Act 5
scene 2 events with Revelation 3.0, Faith 2.0 and an offline Arunmor File
Server. Each bank contained a marker file. The scheduler held at the saved
deadline and dispatched one second later. Formatting removed the marker in
each case and preserved capacity and offline state. The 2 Gq bank received
no program, the 3 Gq bank received Tracker 1.0 at 0, and the 6 Gq bank also
received Faith 2.0 at 3.

All three dispatches created the login and the 50,000-credit assignment
with its File Server access code. They used seven RNG draws and produced
identical tracked infections. They scheduled scene 5 in 120 seconds and
scene 6 in 600 seconds and preserved the unrelated events. The formatted
bank, offline state, login, assignment, infections and deadlines survived
reload. The [campaign startup check](../../tests/session_startup.cpp)
covers the corresponding placement, grant and save round trips.

#### Paired Arunmor launches

The Linux scene at `0x0814d700` calls the CounterAttack factory
`0x08147850` on each dispatch. The factory formats the file bank and
appends a RecordBank account before the scene gives the mission. The macOS
scene at `0x1001217e0` uses factory `0x100129830`, which clears the file
bank at `0x1000e0b90` and appends the account at `0x1000ec9e0`. Neither
entry checks for an existing CounterAttack assignment. The Ghidra revisions
were `1792877132011:57ded7a6:28` and `1792887617858:2b0e7620:81`.

A windowed macOS 1.6.9 probe resumed the
[paired Act 4 route](#repeated-leader-and-infiltration-offers). It set the
faction to Arunmor, staged Revelation 3.0 and Faith 2.25, and queued another
scene 2 event 30 seconds after the first. Each dispatch appended a
CounterAttack assignment with its own File Server login, code and briefing.
The probe reopened after the first launch and added a marker file. The
second launch removed the marker and replaced the tracker and Faith. It
retained the earlier login record and appended another. After reopening,
both assignments and accounts remained, along with the replacement files
and both pairs of two-minute outbreak and ten-minute raid deadlines.

The bundled `world.plot-scene` uses
`assign_repeatable_special_delivery_with_credentials` and the existing
`org.hackerelite.base:plot.revelation-launch.counterattack*` catalog
entries. The campaign startup check compares both sets of grants, data
replacement, seeding draws and deadlines through a record round trip.
The [collision check](#campaign-delivery-account-name-collisions) exercises
the same launch with matching logins.

#### Paired CounterAttack raids and recovery

The macOS scene 6 handler (`0x1001225b0`) sets one stop byte and one
recovery byte at plot offsets `+0x289` and `+0x28a`. The scene 5 handler
(`0x1001221d0`) clears the stop byte and returns before seeding or
rescheduling. Scene 6 sets the same bytes on each call. The recovery
entry (`0x100129eb0`) tests completion bit 4 before the notice, and
`0x100122a20` settles the first matching assignment. Linux
`0x0814a300`, `0x0814e160`, `0x0814e8a0` and `0x0814e6d0`
have the same checks and order. Ghidra revisions
`1792887617858:2b0e7620:81` and `1792877132011:57ded7a6:28`.

A windowed macOS 1.6.9 probe staged two Arunmor launches 30 seconds apart
with equal program versions to get three-minute outbreak intervals. Both
raid deadlines came before the next pending outbreak. After the first
raid and a save reload, clearing the tracked hosts through the native
disinfection entry removed the first assignment and added 50,000 credits
once. The second assignment, second raid and one containment deadline
survived reopening. The second raid added another notice. Only the first
pending outbreak consumed the shared flag. The other seeded a new infection
and queued a successor. Clearing that infection added no award or report.
Reopening retained the second assignment, the `ARU` result, the one
containment deadline and the surviving outbreak chain.

The standalone Console fixture uses both bundled launches and transfers
the first issued Faith with File Copier. Console clears the infection before
and after the raid, and again after the surviving outbreak. The fixture
checks the two raid notices, one reward, first-assignment removal, ordered
reward mail and the single containment report through reopening.

#### CounterAttack recovery without an assignment

The macOS disinfection callback (`0x100129eb0`) publishes the containment
notice before calling the award helper (`0x100122a20`). With no matching
assignment, the helper returns before setting completion bit 4. The
callback still records victory and schedules Act 5 scene 3 three hours
later. The Linux callback and award helper (`0x0814e8a0` and `0x0814e6d0`)
follow the same order. Ghidra revisions `1792887617858:2b0e7620:81`
and `1792877132011:57ded7a6:28`.

A macOS 1.6.9 probe ran in a 923 × 717 window on a 1792 × 1120 display.
After the first raid armed the gate, the debugger removed both assignments
through the native expiry helper (`0x100122df0`) and reopened the save.
Native disinfection (`0x1000d9aa0`) of the last tracked host sent
“Revelation has been destroyed” and queued the first report. After the
remaining raid and ticks ran, the debugger invoked scene 5 through
`0x10011bf30` to seed a second outbreak. Clearing its last host sent the
notice again and queued a second report. Across both recoveries and
reopens, the balance stayed fixed, completion bit 4 stayed clear and
the victory code kept the `ARU` prefix.

The standalone Console fixture abandons both assignments through the
checked mail operation. It uses Faith to clear the first infection
and the one seeded by the remaining saved outbreak tick. It checks both
notices and deadlines, the victory code, the clear completion bit and
unchanged balance and ratings across the save round trips.

#### CounterAttack settlement on timed shutdown

A second windowed macOS run reopened the raid gate with 20 tracked
infections. The debugger invoked native disinfection on 19 hosts and left
one running Revelation 3.0 infection. To isolate settlement from fresh
spread, the probe replayed the same seeded mask-2 and mask-6 draws and
temporarily gave the selected host a positive infection version. Both
draws selected that host. `Computer::Update` (`0x1000dadf0`) left the
source running and the assignment pending at an infection age of 180
seconds. At 181 seconds it cleared the file bank and stopped the source,
which still stored the same infection date and version. The callback at
`0x100129eb0` removed the last tracked host, settled objective 4, added
mail and recorded the `ARU` prefix. The next scene 3 was due three hours
after shutdown. The completed objective, cleared assignment, prefix and
report deadline survived a save and reopen before offline recovery.

On macOS, `0x1000d9f20` restores the running flag, then calls `0x100129eb0`
for a positive infection version before clearing the version and deletion
flag. The callback checks the empty list even when it finds no matching
address. The Linux sweep at `0x0810aec0` reaches the same check through
`Computer::DisinfectRevelation` at `0x08109d90`. Ghidra revisions
`1792887617858:2b0e7620:81` and `1792877132011:57ded7a6:28`.

A windowed macOS 1.6.9 probe ran that offline branch on the saved shutdown
host. With objective 4 complete it kept the single notice and report.
The debugger then reloaded the shutdown save, cleared completion bit 4
with the assignment already absent and advanced the clock ten seconds.
The restart sent a second notice and queued another report for three
hours after restart. Both deadlines survived reopen. The balance and
infection date stayed fixed. The standalone Console fixture covers both
branches through the saved timed shutdown and the security reset.

#### CounterAttack raid and restart at the same deadline

Linux `EventScheduler::ScheduleEvent` (`0x08169de0`) keeps insertion order
at equal dates. The type-3 security sweep (`0x0816cd70`) reaches the offline
restart in `Computer::CheckForSecurityBreaches` (`0x0810aec0`). The raid
handler (`0x0814a300`) arms recovery, and `Disinfected` (`0x0814e8a0`)
checks that gate after removing the address. With a pending assignment, an
unarmed gate and one remaining infection, the restart pays and schedules a
report if the raid runs first. A restart before the raid clears the infection
while the gate is still unarmed. Ghidra revision `1792877132011:57ded7a6:28`.

A windowed macOS 1.6.9 probe branched from a private copy of the first
save. It generated Arunmor's File Server through `0x100139b70`, ran two
native launches through `0x1001217e0` and kept one tracked host offline.
Both assignments had distinct access codes. The debugger staged scene 6
and a type-3 notification at the same deadline before the rest of the
queue. Native save and reload preserved both orders.

| First callback | Credit award | Active CounterAttack assignments | Published mail | Containment report |
| --- | ---: | ---: | --- | --- |
| Type-3 restart | 0 | 2 | Raid | None |
| Scene 6 raid | 50,000 | 1 | Raid, then recovery | Scene 5.3, due three hours after dispatch |

The scheduler (`0x1001427f0`) left both events pending at equality and
dispatched them one game second later. Type 3 (`0x100143de0`) scheduled
its successor eight hours from the tied deadline in both orders. Both
branches reached phase 5.6. The reopened saves kept the recovery gate
set, the computer running and the infection date unchanged. Raid first
also retained objective 4's completion, the later assignment and the
`ARU` victory suffix. The probe staged the deadline tie.

`console-page-contract` runs both insertion orders against a saved
deadline. It checks equality, both mail outcomes, the award, retained
assignment, the eight-hour security successor and the containment
deadline. Both branches reopen with the computer running and the
infection cleared without changing its recorded date.

<a id="scheduled-campaign-expiry"></a>
`Run_Act3Scene1` at `0x08149be0` calls
`PlotGenerator::PlayerFailsSpecialMission` at `0x08146510` before its own
mail, news and successor. `Run_Act5Scene2` at `0x0814d700` calls it for
several active assignments before its branch. The failure helper gets the
description for the supplied number, scans the Player's assigned list,
removes the first exact match and destroys it. A missing match exits without
an effect. The `Mission::~Mission` entries at `0x081057d0`,
`0x081058e0` and `0x081059e0` release mission-owned allocations.
The helper has no rating, payment, mail or completion-mask write.
This read used the pinned Linux program at revision
`1792877132011:57ded7a6:3`. Selected scenes use the stable saved objective
number to identify the assignment and the same saved scheduler for the deadline.
[Selected expiry contract](../content/sessions.md#scheduled-campaign-expiry)

#### Tied Act 3 expiry deadlines

A windowed macOS probe added two Act 3 scene 1 events at the same time
using the native insertion routine `0x100142270`. It used a checkpoint
with Maiden Flight active for factions 1 and 2, and the paid checkpoint
from the [counteroffer branch](#macos-maiden-flight-and-the-arunmor-counteroffer)
for faction 1. Save and reload retained the two staged events and any
later Act 3 scene 1 deadlines.

At the exact deadline the scheduler left both events queued. One second
later it ran both. The expiry call at `0x100122df0` removed the active
assignment once, with the other assignments, balance, scores and
completion mask intact. `0x10011f7c0` published two type-0 bulletins in
each case. Faction 1 also received two ARC warnings. Each dispatch added
an Act 3 scene 2 deadline, and another native reload retained both and
the later queued events. Ghidra revision `1792887617858:2b0e7620:50`.

The standalone `GameSession::prepareWorldUpdate` replay checked both
sides of the deadline in all three cases. It supplied the hour offsets
from the captured successor dates and matched the assignment, reward and
publication outcomes and all six successor dates. The session codec
round-trip retained the final state.

<a id="campaign-board-placement"></a>
The board branch goes through `CompanyUplink::CreateMission` at
`0x08103920`. It stamps the current date for a mission with the year-1000
creation sentinel. It scans from the head and inserts at the first strictly
older date, or appends when there is none. `BBSScreenInterface::AcceptClick`
at `0x0808b7f0` checks the automatic-accept rank and transfers the same
mission through `Agent::GiveMission` at `0x08101cf0`. The latter publishes
its links and access codes after assignment and any advance. This read used
the same pinned Linux program and revision as special-assignment settlement.
The selected scene factory stamps the current world date and uses that
placement order. The existing board and Contact paths own Player admission.
[Authoring and storage contract](../content/sessions.md#campaign-board-offers)

`NotificationEvent::GiveMissionToNPC` branches past type-0 offers at
`0x0816bda7` in Linux and `0x1001445dc` in macOS. The branch precedes the
priority and seven-day age checks. The direct `Agent::GiveMission` calls
among the 39 Linux scene handlers occur in Act 4 scenes 1–3 and 7–9, and
Act 5 scene 2. All take their recipient from `World::GetPlayer`. The
direct calls in the ARC reply handler and Agent Directory delivery
script use the same recipient. Revisions `1792877132011:57ded7a6:28`
and `1792887617858:2b0e7620:3`.

The campaign startup check takes the actual Tracer board offer from
Act 4 scene 1. It marks that offer and an ordinary control as priority
on a private fixture, with an NPC whose rank meets the Tracer viewing
requirement. The dispatch assigns the control and retains Tracer with
its private grant. The Player's Contact path separately takes Tracer
from the board and uses the granted File Server account.

<a id="campaign-assignment-abandonment"></a>
`MissionInterface::AbandonClick` at `0x0807c890` checks the captured assignment
on confirmation, calls `MissionGenerator::MissionFailed` at `0x0812f100` and
removes the assignment. `MissionFailed` applies minus twice the difficulty to
Uplink score, then sends the ordinary failure notice from the raw employer.
Only type 20 takes the separate fine branch. Neither function writes the
special completion mask. The tracer and counterattack constructors at
`0x08148b50` and `0x08147850` set the employer independently of the mailbox.
This read used the pinned Linux program and revision recorded for
special-assignment settlement. A custom standalone assignment with no
company mapping uses its captured contact for the raw sender.
[Abandonment contract](../content/mission-contact.md#campaign-assignment-abandonment)

The console flag, deletion callbacks, LAN exception and queue timing are
recovered above. Input,
listing and lifetime are implemented by ConsolePage for ordinary company and
Uplink Test targets. The selected mainframe constructor below now captures native
type-4 facts; [captured mainframe access](#central-mainframe-access) uses the shared
controllers. Live kind-8 generation uses the selected v19 path. The optional
[saved version observation](../content/sessions.md#saved-revelation-observations)
now preserves known clean/infected versus unknown facts without running these
operations. Legacy bodies leave the infection date uncaptured. Native
constructor zero is now emitted by the selected company, population, record
database, initialized-role and dynamic factory scripts. The
`computer-revelation-v1` host retains custom values or omission without changing
existing saved computers. [Authoring contract](../content/world.md#computer-revelation-birth-observations).
The [mission plan](../MISSIONS_PLAN.md) retains
these dependencies and the final default/custom saved journey.


The independent news vectors and permutations cover exact address matching,
first-match ordering and the complete 4,096-entry bound. Query replacements
cover changed outcomes, fresh VMs, feature/schema/signature errors, forbidden
hosts, invalid indices, malformed results, module failure, budgets and cancellation.
Deferred default/custom checks cover full/partial/already-paid settlement,
signed odd values, delivery-time news, full-only/wrapping/unknown progress,
no-news retries, abandoned/unmatched claims, late/swallowed failures and stale
or cancelled publication. Saved full, partial and changed-query checkpoints
continue in fresh processes; opening under a failing query remains read-only.
Logging modes retain equal state/RNG. These are backend checks with synthetic
worlds, not a Player console, generated remove-computer journey, retail execution
or physical-input proof.


## Central-mainframe construction

Read-only recovery reused the project/program/hash recorded in the remove-computer
section and saved revision `1792877132011:770c9b27:4`. No database changes were made.

| Native function | Address | Contract |
| --- | --- | --- |
| WorldGenerator::GenerateCentralMainframe | `0x081587f0` | Create a base Computer of TYPE 4 at an unlisted location. It is private, trace action 9, with Monitor/Proxy/Firewall and an admin account at security 1. Government alone is untargetable. |
| NameGenerator::GenerateCentralMainframeName | `0x0813f860` | Append Central Mainframe to the raw company name with one leading space. |
| HighSecurityScreen::AddSystem | `0x0810ed50` | Append the child option with initial security 10. The factory adds password then voice, returning to main menu page 3. |
| NameGenerator::GenerateComplexPassword / GeneratePassword | `0x0813fe10` / `0x0813fd80` | Draw and length-check a discarded pool word, draw another for a nine-byte zero-padded copy, draw 0..4 mutations, then index 0..7 before letter 0..25 for each. The ninth byte remains zero; return bytes before the first zero. |

The factory draws location/IP, normal trace speed `(5,0.5)`, normal login difficulty
`(80,12)`, normal bank capacity `(100,40)`, then normal file count `(10,5)`.
The Monitor, Proxy and Firewall levels are signed integer `(size-offset)/3`, each
clamped to 1..5, for offsets 1, 8 and 10. All three are present even for a small
company. The gate has password/page 1 and voice/page 2; each returns to page 0.
The main menu offers File Server/page 4 at security 3, Logs/page 5 at security 1,
and Console/page 6 at security 1. Child pages return to menu page 3.

Each file draws kind 1..2, normal size `(6,4)`, encryption and compression flags,
then the name suffix 0..99998. Compression level is drawn before encryption
level, when each flag is set. Native insertion does not grow the bank on failure.
After files, draw 0..9 background logs. Each selects a random location and writes
world date, source address, owner one space, type 1, suspicion 0 and Accessed File
metadata into independent visible/original copies. The argument order is proven
by [SetProperties](access-log-tracing.md#generated-background-logs). The complex admin password
comes last. The native full-world location container differs from the standalone
ordered captured-host container; the existing factory adaptation remains explicit.

Assembly at `0x081588e9..0x0815890f`, `0x08158b27..0x08158b47`,
`0x08158e42..0x08158ea6` and `0x08158f65..0x08158f87` switches the x87 control
word to truncation toward zero for the signed-32 conversions. Speed, difficulty,
capacity, count and file size have no extra binary32 store between the normal
result and conversion. The shared extended-number helper retains the normal
sampler's twelve draws and intermediate binary32 sum stores.

The selected world.central-mainframe provider owns these birth decisions and
uses the common C++ private world adapter. New challenge hosts capture data;
they do not grant authority or drive navigation. Default files/logs/passwords,
custom requirements and save/reselection checks are separate from live gameplay.
[Current authoring contract](../content/world.md#selected-central-mainframe-creation).
Mask-4 mission birth/admission is implemented. The
[paid Desktop continuation](#paid-remove-computer-continuation) composes these
facts with live access and shutdown. Full native startup ordering and population
remain open. The [ordinary company constructor](#ordinary-company-lan-population)
now uses the same selected factory before the LAN, including the mainframe in
later placement and log-source draws.


## Central-mainframe access

Read-only recovery reused the pinned project, program, hash and clean saved
revision `1792877132011:770c9b27:4` above. GenerateCentralMainframe `0x081587f0`
configures parent page 0, UserID page 1 and generic voice page 2. Both children
return to 0; Proceed goes to main menu page 3. The company name is each title.
The native menu subtitle is Central Mainframe Main Menu. Its options are
` File Server` at page 4/security 3, `View logs` at page 5/security 1 and
`Console` at page 6/security 1, each with return page 3.

HighSecurityScreenInterface::Create `0x0809b8c0` copies the remote security only
into the child matching the previously displayed page, and only below 10. It
then requests BeginTrace for each non-10 requirement when Monitor is running.
Initial mainframe entry has no previous child, so captured levels are retained.
SystemClick `0x0809c0e0` runs the configured child; status and title both navigate.
ProceedClick `0x0809bf40` takes the maximum requirement level, starting at 1.
Below 10 and with a next page, it sets Valid/security, runs that page, resets
requirements and increments Player high-security count. Incomplete entry does nothing.

VoiceAnalysisScreenInterface::FinishVoicePlayback `0x080b8410` resolves the current
computer's company and compares the raw sample name with its administrator.
ClickAccess `0x080b84e0` supplies Admin/1 only after a match, then returns to the
configured page. This decision is shared with banks and has no bank-type guard.
The existing [voice evidence](voice-identification.md) owns playback and lifetime.
RemoteInterface::RunNewLocation `0x080aed20` checks running separately from
external-open. Private entry compares the ghost computer's raw company with the
target's company; a mismatch disconnects/resets and displays the private failure page.

The standalone connection candidate composes admitted entry review with the
existing checked route/log publisher. It retains the established adaptation of
preflighting rejected connection outcomes before any live destination publication.
Lua owns connection decisions, parent levels/traces, voice identity and menu
permission thresholds. C++ owns screen choice, typed child proof, navigation and
atomic publication after text/layout preparation. Existing saves retain parent
facts, credentials, files, logs and RNG, with no transient authority on restore.
No new Lua host surface or save fields are required.
[Authoring and ownership contract](../content/authentication.md#captured-mainframe-access).
Independent menu, page and permission expectations live in
[the native fixture](../../tests/fixtures/mainframe_native.h).
The focused Desktop fixture starts with selected constructor output and disabled
systems; a separate entry case retains Monitor to check partial-row tracing.
It does not prove native pixels, audible playback, physical input or a paid mission
journey. The separate [generation checks](../../tests/remove_computer_generation.py)
compare independent kind-8 numeric/RNG/text vectors, complete constructor output,
custom providers, failure rollback, stale live publication, automatic/Contact
admission and saved restart. The payment-store boundary in
[the fixture](../../tests/fixtures/remove_computer_generation.py) retains seed
303001, where binary32 storage changes the rounded payment from 11600 to 11700.

## Paid remove-computer continuation

The [Desktop journey](../../tests/remove_computer_journey.py) composes the
recovered kind-8 generator, mainframe access, Console and deferred claims above.
Its captured midcareer world has tools, an answerable administrator and no
mainframe, voice sample or assigned offer. An independent native constructor/RNG
fixture selects a bounded live-generation vector. Only opening offers are
disabled in the default test provider; live family selection, birth, terms and
cadence retain the default rules.
The captured recovery phase falls before the next custom generation event. The
[scheduled generation check](#same-name-mainframe-fallback) covers a birth while
an identically named mainframe is offline.

The journey accepts the generated job, submits a no-news retry, discovers the
company public server through InterNIC, adds its administrator phone through
contacts, records that phone with Voice Analyser and stores the sample in Memory.
A same-company bounce reaches the private mainframe. Proxy/Firewall Disable,
Password Breaker and replay of the stored recording earn the parent grant.
Console deletes USR/LOG/SYS and shuts down the actual target. LOG cleanup marks
each populated visible slot while preserving the originals. A second retry while
offline earns no reward. The scheduled security sweep supplies destruction news;
Reply/Send then earns the reward shown in Finance, Status and employer mail.

| Selected rules | Observed consequence |
| --- | --- |
| Default | Automatic admission, actual full deletion, type-6 news, full payment and one system-destroyed count. |
| Custom | Contact half-upfront agreement, payment 777, refused USR erase, type-5 partial news and remaining payment 194 after both native halvings. No system-destroyed count. Future offers use a 1,800-second cadence. |

Fresh processes resume assigned, offline, queued-claim and paid checkpoints.
Complete saved world/RNG results must equal uninterrupted play after payment and
at every generation boundary until two further kind-8 offers appear. Input
checkpoint bytes and timestamps must remain unchanged. The scenario advances
captured game dates to known event boundaries while C++ presentation queues and
real phone/playback clocks run; it does not prove elapsed wall-clock gameplay,
full career/startup population, LAN, positive Revelation plot effects, native
pixels, audible output or physical input. Existing rule-specific checks own
rollback and independent arithmetic coverage.
