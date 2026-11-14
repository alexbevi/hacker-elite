# Ordinary mission generation and lifecycle

Read-only planning recovery, 2026-11-14. This extends the existing
[board](mission-board.md), [mission detail](mission-details.md) and
[mail completion](mission-mail.md) evidence. The
[implementation plan](../MISSIONS_PLAN.md) separates recovered behavior from
proposed standalone APIs. No mission runtime is implemented by this record.

## Reference and scope

Project `/Users/alex/Uplink.gpr`, exact program `/Linux/uplink.bin.x86`,
x86:LE:32:default/gcc, image base `0x08048000`, 6,710 functions, analyzed true.
Ghidra 12.2/MCP 7.0.0 responds through PID 9614. Manager status, instances and
doctor were checked; doctor retains its known basename/qualified-path mismatch,
while exact-program MCP reads succeed. Imported metadata and a fresh disk hash
agree on SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Function reads retain revision `1792877132011:770c9b27:3`, unsaved false.
The standalone source baseline is `1c37442`; the ScummVM reference remains
read-only and clean. No annotations, repairs, native execution or retail content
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
| WorldGenerator::GetRandomCompany | 0x08154c80 | Choose from the company tree's converted index array; exclude Player, Government, Uplink, Sample Company, plot companies and companies failing the checked eligibility field. Exact meaning of that field needs its setter trace. |
| WorldGenerator::GetRandomComputer(int) | 0x0815a0d0 | Filter the converted computer index array by type mask and checked state flags, excluding Government. If none remain, generate a computer for a random company. Flag meanings and constructor effects need further recovery. |
| WorldGenerator::GetRandomLowSecurityComputer | 0x0815a400 | Repeatedly select a computer until no proxy/firewall is running and the checked security value is at most 7. Confirm that field's meaning before mapping it to new world data. |
| MissionGenerator::Generate_StealFile / Generate_DestroyFile | 0x0813ed20 / 0x0813dad0 | RandomNumber(2) selects single-file/low-security target or all-files/broader target. An employer/target-owner match returns no job rather than rerolling. |

The BBS page and CompanyUplink::Update `0x08103310` generate nothing. The
constructor's empty list is not the native playable world's initial board.
Converted BTree order is not automatically lexicographic order. Replacing the
candidate population or iteration order changes random choices.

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
probability-table bytes or name-generation equivalence. Recover those before
claiming exact default generation arithmetic or draw order.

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
draw; at least 100 succeeds without a draw; the middle branch compares
RandomNumber(100) inclusively to the threshold. More money requires a nonzero
max payment distinct from current payment. A money request consumes its attempt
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
