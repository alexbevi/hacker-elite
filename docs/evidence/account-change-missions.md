# Account-change missions

## Scope and reference

This recovers ordinary type-7 ChangeAccount generation, completion and its
required money-transfer investigation. Typed deferred Player claims now compose
rewards and investigations. Typed offers now use automatic/Contact admission;
default type-7 generation now publishes these typed offers. Generated default/custom
paid UI continuation is covered below.
Captured-name trace-user queries remain read-only; deferred Player mail now
composes their results with tracking, rewards and caught consequences. Non-self
Player trace admission now uses the ordinary board/Contact mechanism. Scoped
customer transfers are implemented separately below. Type-3 Balance/Loan/TraceTransfer remains
covered by [financial missions](financial-missions.md).

Read-only MCP calls identify project Uplink, exact open program
`/Linux/uplink.bin.x86`, language `x86:LE:32:default`, gcc, base `0x08048000`,
6710 functions and imported SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Function responses retain revision `1792877132011:770c9b27:4`, unsaved false.
Manager status/instances identify ready PID 9614 at port 8089; doctor retains
the basename/full-path reporting mismatch. Exact MCP program identity was checked
separately during the original source inspection.

## Native entry points

| Qualified function | Address | Contract |
| --- | --- | --- |
| MissionGenerator::GenerateMission(int, Company*) | `0x0813ee60` | Type 7 independently chooses two type-8 bank computers, then calls Generate_ChangeAccount. A null result does not trigger a reroll here. |
| MissionGenerator::Generate_ChangeAccount | `0x081335f0` | Chooses accounts, terms and amount; captures both balances without transferring money. |
| MissionGenerator::IsMissionComplete | `0x081325e0` | Dispatches type 7 to the account-change evaluator. |
| MissionGenerator::IsMissionComplete_ChangeAccount | `0x08130fa0` | Accepts original transfer evidence on either side or the captured-balance fallback; reply body is unused. |
| BankAccount::HasTransferOccured(char*, char*, int, int, bool) | `0x08108a40` | Matches original outgoing/incoming metadata. True selects either-side evidence. |
| MissionGenerator::MissionCompleted | `0x0812f480` | Common payment, Uplink/moral scores and consequence dispatch precede link hiding and the success cue. |
| ConsequenceGenerator::MissionCompleted / MissionCompleted_ChangeAccount | `0x08123d90` / `0x08122240` | Type-7 completion always requests a money-transfer investigation for the Player; an NPC completion does so when R(100)<30. |
| MissionGenerator::Generate_TraceUser_MoneyTransfer | `0x081363e0` | Creates a type-6 investigation with source-account access, the culprit and receiver identity; Player culprit gives NPC priority. |
| Computer::GenerateAccessCode(int, char*, char*, unsigned int) | `0x08109b30` | Formats an existing numeric account/password as an access code; it creates no account or credential. |
| Agent::AttemptMission_ChangeAccount | `0x081008b0` | Connects to the source, requests settlement as the Agent and calls the completion consequence without checking the transfer result. |
| Agent::AttemptMission_TraceUser | `0x08100200` | Reads the culprit and first link, then scans that Computer's inherited log bank. There is no account-bank or receiver-field branch for MoneyTransfer jobs. |

## Generation and arithmetic

Native generation performs these operations in order:

1. Truncate Normal(7,2) directly from the x87 result, then clamp difficulty d to
   at least 7. Minimum rating is min(d,10). Payment mean is d*1700, converted to
   binary32; deviation is the signed dword product d*1700 times the binary64
   constant 0.3, stored as binary32. The lower branch uses 11900 and 3570.
2. Draw the payment normal and store its result as binary32. Draw R(3) before
   selecting the accounts. Acceptance rating later becomes min(d+R(3),10).
3. Select one account from each supplied bank using its native account order.
   Both account pointers must exist. Reject if either owner name equals the
   Player's handle. This compares names, unlike the registered-reference checks
   used by generated type-3 transfer tracing. There is no same-bank or
   same-account rejection and no reroll on these failures.
4. Draw Normal(mean, deviation) for the amount. Mean is the signed source
   balance times binary32 0.5, stored as binary32; deviation is that integer
   balance times binary32 0.4, stored as binary32. The integer is loaded by FILD
   before multiplication, with no preceding binary32 balance store. Truncate
   the returned x87 result and use signed division to round toward zero to a
   multiple of 500. Reject a nonpositive result.
5. If this amount exceeds the signed source balance, replace it with truncation
   of source balance times binary64 0.9. There is no second positivity check or
   rounding to 500 after this replacement. Do not add one in the default rule.
6. Capture source reference, destination reference, amount, source balance and
   destination balance in the five completion fields. No balance, loan, log or
   password is changed. Truncate the earlier binary32 payment and round toward
   zero to a multiple of 100; maximum Contact payment truncates payment times
   binary64 1.1.
7. Consume R(96) hours and R(60) minutes for a backdated creation value even
   during live generation. Initial offers use the generated date and live
   offers use current world time. Create the ordinary type-7 board job with
   the source-bank link and the source computer as the target answer.

MissionGenerator::Generate_ChangeAccount `0x081335f0` in GOG Linux x86 uses
NumberGenerator::RandomNumber `0x08143e80` for acceptance and both backdate
draws. The default `org.hackerelite.base:missions.generate` rule scales one
31-bit draw per call. The [independent vectors](../../tests/account_change_generation.py)
compare the resulting ranks, dated offers and RNG.

The financial account order and normal/RNG implementation retain their existing
[native contracts](financial-missions.md#canonical-bank-and-account-facts).
The one-line description is the donation job. The brief names the source owner
and account, destination bank/account and requested amount. Contact's money and
security answers identify defended financial systems; no fine or expiry event
is added by this generator.

Disassembly distinguishes the stores and conversions from decompiler ROUND
notation. At `0x08133613..0x08133635`, the code saves the x87 control word,
sets its high byte to 0x0c and performs FISTP, then restores it. Payment is stored
as binary32 at `0x0813371a` and reloaded before FISTP at `0x08133bdb..0x08133bff`.
Amount parameters are stored to binary32 at `0x08133991` and `0x0813399b`; its
returned value goes directly to FISTP at `0x081339c4`. Signed division/multiply
and the initial positivity test are at `0x081339d0..0x081339f0`. The optional
0.9 replacement at `0x08133a00..0x08133a19` follows that test. Constant reads
confirm binary64 0.3/0.9 at `0x081b8988`/`0x081b8990`, binary32 0.4 at
`0x081b84a8` and binary32 0.5 at `0x0818ea4c`.

### Player-owner and amount cutoffs

A local Ghidra replay of the [pinned GOG Linux x86 executable](#scope-and-reference)
entered `Generate_ChangeAccount` at `0x081335f0` with an employer and two
populated bank arguments. It ran the compiled account selector `0x08109090`
and the uniform and normal generators `0x08143e80` and `0x08143d90`.
The adapters supplied the ordered account arrays, Player handle, libc draws
and string operations. Both account indexes were selected before the first
owner comparison. The counts start at factory entry, after the caller's
bank selection.

| Staged selection | Draws | Owner comparisons | Result |
| --- | ---: | ---: | --- |
| Source owner `Agent` | 27 | 1 | Null return |
| Destination owner `Agent` | 27 | 2 | Null return |
| Same account owned by `agent`, balance 0 | 39 | 2 | Null return |
| Same account owned by `agent`, balance 6,000 | 39 | 2 | Reached amount formatting with 3,000 credits |

The three null returns preserved both balances and consumed no backdating
draws. The positive control stopped at amount formatting before the mission
object was built. The standalone `account-change-generation-contract` checked
the no-offer cases, case-sensitive comparison, same-account offers and final
RNG state against [independent vectors](../../tests/account_change_generation.py).

### Empty public banks

Read-only Linux x86 recovery at revision `1792877132011:57ded7a6:3` confirms
`BankComputer::GetRandomAccount` `0x08109090` returns null for an empty array
without drawing an account index. `Generate_ChangeAccount` `0x081335f0` calls both
account selectors and then asserts on either null. A financial framing fallback
can create an empty public bank, including on a saved world that continues to
draw type-7 jobs. The standalone default preserves both bank draws, the terms
draws and one account draw per populated side. It declines the attempt at the
native null-check boundary and publishes the consumed RNG and successor
deadline. The retail reference asserts at that boundary.

The account-change vectors cover empty source, empty destination and both
empty. The [Linux constructor replay](financial-missions.md#empty-accounts-at-offer-construction)
verifies the draw counts and the source-first assertion with both accounts
missing. The [framing generation check](../../tests/frame_user_generation.py)
reopens an assigned financial framing mission with a default or replacement
public bank. A scheduled type-7 draw advances RNG and the deadline while
preserving the bank and the assignments. The following draw publishes a new
financial framing offer for the same bank.

## Selected ordinary generation

Fresh read-only decompilation of GenerateMission and Generate_ChangeAccount and
bounded inspection of its existing disassembly confirm the generation contract
above at the same revision. Default missions.generate now dispatches type 7
without changing rank weights or rerolling rejected attempts. Its Lua
account_change factory owns selection, numeric/RNG order and catalog recipes
missions.account-change.*. MissionGeneration's v18 financial_balance observation
and account_change_offer operation resolve canonical identities and capture
both balances into the existing AccountChangeObjective. Contact's source-name
answer uses the new contact-target field in the ordinary named offer setters.
There is no transfer during generation and no additional saved field.
[The authoring contract](../content/mission-generation.md#account-change-generation) is the
canonical API definition.

[Independent vectors](../../tests/account_change_generation.py) use rational
arithmetic with explicit binary80 operations/binary32 stores and the standalone
RNG stream. They compare initial/live rank-10 bank/account order, both captured
balances, amount, payment, ratings, all English texts, Contact and stable dates.
They distinguish the payment binary32 store and direct amount truncation, permit
same-account offers, cover cross-bank and case-sensitive owner-name selection,
reject both Player-name positions and preserve negative/nonpositive handling.
Unknown banks, empty account lists, missing account references,
provider/module/late failures, invalid arguments and legacy/cadence host
isolation retain their explicit outcomes.
Generated default/custom objectives survive byte-identical encode/decode while
caller, money, loans, logs and credentials remain unchanged. Custom terms,
negative amount and cadence prove selected policy without native-policy fallback.
The native 0.9 replacement remains in the rule; the default Normal bounds do not
reach it for these positive-balance vectors. No native executable comparison,
libc-seed equivalence or earned recurring UI play is claimed.

## Completion and original evidence

Let S0 and T0 be the captured source/destination balances, S and T their current
balances, and A the captured amount. The evaluator resolves both accounts before
testing evidence. Missing accounts assert in native code; a standalone query
must report unavailable/unsupported facts rather than inventing success.

HasTransferOccured examines the original arrays, not the visible statement rows.
The [shared-log recovery](financial-missions.md#statement-and-transfer-dependencies)
establishes bank-account+0xe8 as that original array. Outgoing type 6 matches
data1 containing both the destination bank string and its signed decimal account
number, with data2 exactly equal to the signed decimal amount. Incoming type 7
uses the source bank/account substrings and that same exact amount. These are
independent substring tests, not token-equality or numeric comparisons. The
evaluator passes true, so either matching side completes the job. Both arrays
retain physical order and holes. Null required data pointers on a visited
transfer entry assert natively; malformed facts need an explicit standalone
unsupported outcome. Actor, date, suspicion, data3 and visible deletions do not
participate.

Without a matching original log, completion still succeeds when:

```text
S <= int32_wrap(S0 - A) and T >= int32_wrap(T0 + A)
```

The dword SUB/ADD and signed JGE/JG at `0x08131120..0x0813117a` establish the
wrapping and comparisons. Larger independent balance changes can therefore
complete a job without one exact transfer. If the condition fails and either
S==S0 or T==T0, the retry reason is "The transfer has not occured." Otherwise
it is "A transfer seem to have occured, verify the amount transfered."
Preserve those native spellings in the English catalog. The evaluator does not
read the mail body, require an attachment or perform the requested transfer.

Common success uses the captured payment status, adds difficulty to Uplink score
and uses a -10 Neuromancer delta for type 7. Disassembly at `0x0812f61c` reads
the type-indexed table at `0x0818fbc0`; the type-7 dword at `0x0818fbdc` is
`f6ffffff`. It dispatches the completion consequence before hiding attached
links and requesting the presentation cue. These effects must share the normal
checked mail candidate; a failed consequence cannot leave a paid/removed job.

## Money-transfer investigation dependency

For Player completion, MissionCompleted_ChangeAccount consumes no admission draw.
For an NPC, the scaled R(100) call at `0x08122283` returns early at values 30..99.
The accepted path resolves both banks and accounts and chooses the source bank's
company as employer.
It calls Generate_TraceUser_MoneyTransfer with the requested amount and actual
completing person, even when completion came from the balance fallback. It does
not require another matching transfer before creating the investigation.

The factory uses difficulty Normal(8,2), minimum 8, payment Normal(d*1800,
d*1800*0.3), acceptance min(d+R(3),10), payment rounding to 100 and maximum
payment truncation of payment*1.1. Unlike type-7 generation, this factory
truncates the normal payment result directly from x87: FISTP at `0x081364c2`
or `0x08136bcc`, without an intervening binary32 payment store. The scaled R(3)
acceptance call is at `0x081364d4` or `0x08136bde` after the difficulty clamp.
Scaled R(96) at `0x081368c2` and R(60) at `0x081368dc` are consumed for hours
and minutes even during live play.
Type-6 completion fields are culprit name, source-bank address and destination
account owner. The brief gives source bank/account, its existing password,
amount and current date. The access code uses the existing numeric source
account/password through GenerateAccessCode, and only the source link is given.
It does not create a temporary administrative account. The factory marks the job
NPC priority when the completing person is the actual Player object.

Do not route this through the computer-breach factory: its source is a bank
account and its continuation includes the receiver identity. The selected
investigation admission, account grant and saved type-6 objective must preserve
those facts. The NPC attempt remains the shared TraceUser path: `0x08100200`
reads the culprit at mission+0x184 and first attached link, scans Computer's
visible array at +0x11c and originals at +0x12c, and follows Computer log-bank
sources. It does not read the factory's receiver field or a BankAccount log bank.
Do not infer a new account-bank walk or subtype timer from the factory name.
Scheduled NPC bank-transfer consequences now reach the shared computer-log attempt
and caught publisher. [Player claims](#deferred-player-claims) now compose their
typed objective, reward and consequence through the shared world transaction.
The [macOS investigator replay](npc-trace-publication.md#a-saved-bank-investigation-with-account-receipts-and-computer-evidence)
follows a generated Player investigation through the original priority uptake
and a saved attempt.

### Selected money-transfer factory

`MissionGeneration::playerMoneyTransferred` / `npcMoneyTransferred` and the
selected `missions.generate` money_transferred export implement this factory as
an owned candidate. [The API](../content/fines-and-investigations.md#money-transfer-investigation-candidates)
defines the new extension contract separately from the native function layout.
Lua owns the NPC chance gate, numeric/RNG order, terms, priority, date and offer
placement. C++ owns canonical actors/account facts, protocol codes, receiver
capture and a checked boundary permitting only the new offer and RNG changes.
The NPC draw precedes lazy account resolution, matching `0x08122240`. The actual
Player wrapper consumes no admission draw, even when an NPC shares its display
name. No transfer execution, computer-breach counter or temporary account is
part of this factory. The caller still owns live completion publication.

Read-only reinspection on 2026-11-19 retained revision
`1792877132011:770c9b27:4` and the pinned binary identity. The factory at
`0x081363e0` reads the source BankAccount password at +0x84 and number at +0xc8
directly. Its brief says the username is the account number, and its
GenerateAccessCode call uses that number/password pair. It never queries the
RecordBank Name. A bank administration Commit can therefore rename a login while
the generated investigation still carries its numeric grant. This native quirk
is preserved rather than replacing the grant with an owner-name login.
The standalone credential owner is the unique password-bearing record with the
matching Account Number. Noncredential metadata rows with the same number are
skipped. Renamed current/owned accounts and a preceding metadata row retain the
same complete factory results in the focused checks.

| Catalog suffix under missions.trace.transfer | Native source |
| --- | --- |
| description | `0x081b5fe8` |
| details | Factory `0x081363e0` stream assembly, beginning at literal `0x081b6010`; captured account/password/amount and current short date are named arguments. |
| money_reason | `0x081b61c0` |
| security | `0x081b61ec` |
| target | Shared literal `0x081b819b` |

The existing trace public-details recipe, rank labels and calendar recipe retain
their catalog owners. The bank brief preserves native spelling and adjoining
sentence fragments. Independent rational/binary32 vectors check admission,
direct extended payment truncation, live/initial backdate draws, priorities,
aliases/current accounts, duplicate admission and exact complete offer/text
values. Separate replacement checks cover changed payment/priority, refusal,
late errors, wrong/missing grants, unavailable mutation hosts, module-load calls,
budget failure and unchanged input state. Saved candidates retain their body-31
receiver/code facts. These checks run on macOS. Scheduled NPC settlement,
investigation and terminal follow-up are checked in the
[NPC attempt composition](npc-trace-publication.md#npc-bank-transfer-attempts).
A [macOS claim replay](#macos-account-change-claims-after-reload) also
observed one investigation created by the original completion callback.
Player claim publication is implemented [below](#deferred-player-claims).

### Captured investigation receiver

Read-only recovery on 2026-11-17 retained the program identity and revision above.
Mission::SetCompletion at `0x08104e80` checks each non-null argument's byte length
is less than `0x40`. It copies A/B/C into 64-byte buffers at mission+`0x184`,
`0x1c4` and `0x204`, with explicit terminating bytes. Mission::Mission at
`0x08105ae0` initializes all three buffers to empty. The money-transfer factory
at `0x081363e0` supplies culprit name, source-bank IP and destination account
owner as A/B/C. The captured receiver is a name, not an account/person reference.
The computer-investigation factory, MissionGenerator::Generate_TraceHacker at
`0x081343b0`, instead passes null as C to SetCompletion. The setter leaves that
constructor-initialized buffer empty. This is a known native value for a newly
created computer investigation, not evidence for filling an omitted old field.

MissionGenerator::IsMissionComplete_TraceUser at `0x081312c0` lowercases A, C and
the submitted message body. A culprit substring completes first. Otherwise a
receiver substring chooses the answer beginning "We've determined that the money
was transfered into an account owned by that person" and requests the hacker's
name. The remaining failure says "This person was not responsible." Neither
failure looks up a current receiver or account. ConsequenceGenerator::MissionCompleted_TraceUser
at `0x08123be0` resolves the culprit and first link and calls CaughtHacking only
when culprit status is zero; it does not use C.

Read-only recovery for the selected query retained revision
`1792877132011:770c9b27:4` and the exact Linux identity above.
LowerCaseString at `0x0804fee0` allocates a copy even for an empty string and
folds only ASCII A..Z. Native empty C therefore remains an empty substring
needle, which matches every body after a failed culprit test. The null-pointer
branch in the evaluator is not an empty-string check. Preserve that distinction
in the selected query. An absent standalone receiver is an unknown historical
fact and is not equivalent to native empty C.

The successful predicate increments the dword at Player+`0x350` when the submitted
Message sender at +`0x90` is exactly `PLAYER`, before common MissionCompleted.
The [existing progress mapping](gateway-seizure.md#current-progress-inputs)
identifies it as lives ruined, already owned by `SessionProgress::livesRuined`
since body 37. Read-only checks of Player::Save/Load at `0x08165ad0`/`0x08165ba0`
confirm the four-byte field at +`0x350`; GameObituary::Evaluate at `0x0805c430`
copies it into the retained report. Completion must update that existing value
rather than introduce a second counter.
The common moral table's type-6 entry at `0x0818fbd8` contains `e2ffffff`, signed
minus 30. These effects and the status-zero caught consequence are prerequisites
for live Player completion; returning a query result alone applies none of them.

C++ [body-31 storage](../content/record-missions.md#investigation-receiver-storage)
preserves optional `traceReceiver` across assignments, offers and NPC queues.
Nonempty values retain the native 63-byte bound. Absent stays absent, including
older records, without inventing a subtype or consulting a current owner.
The selected factory supplies this field. The
[selected stateless query](../content/record-missions.md#trace-user-completion-query)
maps the native culprit-first and receiver-only decisions to
`org.hackerelite.base:missions.trace-user`. Lua owns the decision and C++ supplies
bounded ASCII substring matching through `host.ascii_contains`. The mechanism
shares the existing financial query's folding operation. Body 59 now preserves
known empty receivers across assignments, offers and NPC queues, while bodies
31..58 retain their nonempty-only wire checks. Decoding omitted history does not
infer native empty C, execute the selected query or look up a current owner.
[MissionGeneration's trace_offer mechanism](../../src/game/mission_generation.cpp)
now captures that known empty value for newly created computer and file-completion
investigations. The money-transfer branch keeps the captured destination name.
This is C++ objective capture from the incident facts; the selected Lua rule still
chooses admission, terms and whether to create an offer. Host arguments and export
signatures remain unchanged, including for legacy selected providers. The runtime
contract changes to identify the new host-result facts; base remains 0.1.0.
Existing saved offers and assignments retain their captured or unknown values.
A failed culprit match with an absent receiver returns `unsupported`, a deliberate
standalone policy. Deferred Player mail now consumes the query as described below.

[Independent fixed vectors](../../tests/fixtures/trace-user-mission.json) and
[the query check](../../tests/trace_user_mission.py) cover ASCII-only folding,
literal substring priority, empty versus absent receivers, UTF-8 byte bounds,
custom decisions, fresh instances, rejected declarations/host calls and safe
failure categories. Deferred mail now composes counter publication, receiver-specific
mail, caught effects and rewards. Non-self Player admission is implemented.
Record/storage contracts and focused CLI checks cover empty versus unknown history, legacy rejection,
complete-world comparison and explicit saves under a failing replacement query.
These checks do not establish live or native-execution parity.

The independent admission oracle now expects an explicit empty receiver on every
new computer/file investigation. Live default and replacement-rule breach checks
retain that fact across saved continuation. NPC uptake starts from generated
offers under default/custom assignment, retains the empty receiver through queue
insertion and save/reload, and inspects it under a changed failing dispatch provider.
These checks cover NPC uptake separately from the Player admission and deferred
claim mechanisms below.

The separate [BankRobberyEvent gate](financial-missions.md#deferred-player-theft-gate)
applies to actual Player transfers from an external account into a registered
Player account. A supported NPC-to-NPC transfer as Player does not satisfy that
endpoint condition. Type-7 default generation rejects player-named owners, so
its scoped transfer path and immediate investigation can be implemented before
general player-account transfers and the delayed robbery/terminal path.

### Deferred trace-user claims

Read-only reinspection retained the pinned Linux program and revision
`1792877132011:770c9b27:4`. IsMissionComplete_TraceUser at `0x081312c0`
increments Player+`0x350` only for sender PLAYER after a culprit match, then calls
MissionCompleted at `0x0812f480`. The common path sends its response, settles
full/half/already-paid terms, applies difficulty and the type-6 moral delta -30,
and invokes the consequence before hiding links. MissionNotCompleted at
`0x0812f380` supplies the automated-response suffix. The two type-6 reason bodies
are the captured-receiver retry and exactly "This person was not responsible."
The latter differs from the type-3 financial failure reason.

ConsequenceGenerator::MissionCompleted_TraceUser at `0x08123be0` resolves the first
mission link to a computer and completion A to a person. Missing identities assert
in retail. It calls CaughtHacking only at person status zero. The standalone live
mechanism rejects unavailable identities and currently rejects a Player culprit;
self teardown remains outside the supported non-self claim path. The existing
selected caught admission and four caught stages own gameplay decisions, code changes,
notices and legal timing. C++ owns identity lookup and private composition.

[The mail API](../content/mail.md#trace-user-completion-mail) defines v14 from this
observable boundary. Lua owns query choice, retries, reward terms, moral delta
and consequence order. C++ records successful-query proof, enforces one
identification per completed assignment and updates the existing optional
SessionProgress::livesRuined before rewards. Known totals retain native 32-bit
wrapping. Unknown historical progress remains unknown rather than inventing a
prior count. Caught effects compose after private ratings and before link hiding
and removal. A checked world publication includes the complete result; nested
failure cannot be swallowed with pcall to consume mail. Runtime v269 identifies
the new VM surface. Base remains 0.1.0 and save body 59 is unchanged.

[The independent mail fixture](../../tests/fixtures/trace-user-mail.json) owns
native retry text and expected counter/payment/moral/timing values.
[The deferred check](../../tests/trace_user_mail.py) starts with authored saved
non-self assignments, preserving default query/reward/caught rules while
postponing unrelated recurring events. It covers full, odd-half and paid terms,
status-zero admission, known-empty and missing receivers, wrapped/unknown counters,
retry/unmatched mail and complete world equality after publication, including
Player progress, culprit ratings/connections and disconnect logs. It also covers
duplicate/stale publication, cancellation before preparation and commit, selected
replacements, late query/caught errors and whole-record/storage rollback.
A fresh process continues saved pending mail; a failing query provider can inspect the same save without
executing a claim or writing it.

Read-only admission reinspection retained the same program/revision.
BBSScreenInterface::AcceptClick at `0x0808b7f0` checks Contact-only acceptance,
then rejects type 6 with completion A exactly PLAYER, then checks acceptance
rank. ContactClick at `0x0808b580` applies that captured-culprit exclusion before
minimum rank and opening Contact. Non-self type-6 jobs have no additional native
family gate. Both ultimately use Agent::GiveMission at `0x08101cf0` for advances
and grants. The shared native admission evidence remains in
[the board mapping](mission-board.md#automatic-admission).

Default missions.board and missions.contact now enable these non-self jobs
through the existing selected APIs. No host, VM or save-format change is needed.
Canonical type-6 validation already requires a resolvable captured culprit and
first-link computer. The authored claim fixture now covers automatic full/half/paid
terms, Contact half terms, selected replacement advances/negotiation, self-target
denial in both callers and stale receiver rejection. Successful admission retains
names, codes, links and terms without running identification or caught effects.
Save/load preserves the accepted assignment and account before its paid deferred
claim. Board and Contact rule checks retain the independent rank/history gates.
These backend checks do not prove earned paid UI, native execution, audible output
or another OS.


### Generated trace-user UI continuation

[trace-user-journey-contract](../../tests/trace_user_journey.py) drives the
existing Desktop controls over a synthetic network with four NPC relays. A saved
NPC ALL-deletion attempt executes through the world dispatcher, formats its actual source and
creates a non-self investigation through the selected completion factory. The
fixture fixes incident seed 4 after canonical opening preparation. The rank-9
agent follows the native relay-count and forged-log branches recovered in
[NPC connection](npc-trace-publication.md#file-attempts-and-establishconnection).
Its private parent suppresses unrelated startup generation while retaining the default NPC
connection, cleanup, chance, investigation generation and claim decisions.
Independent generator contracts above retain the native numeric/RNG expectations.

The default journey automatically accepts the generated offer. The custom journey
uses Contact, its generated information and a half advance. Both retain the
captured culprit, known empty receiver, temporary level-3 account and first link.
The UI first verifies the granted account's limited permission, then uses actual
Password Breaker work for admin log access. It parses predecessor addresses from
rendered connection/routing rows, follows all four relays and stops at the
origin's outgoing log. When forged evidence removes the predecessor clue, it
launches the installed Log Undeleter and targets visible rows until restoration
reveals that clue. Each accepted recovery must copy exactly its selected original
without changing any other world value. The origin login title supplies the
submitted owner name; navigation never uses the captured culprit or a hardcoded
origin jump. All four relays and the origin begin hidden and absent from saved
Links. Each rendered predecessor address goes through the installed
[IP Lookup](world-link-policy.md#ip-lookup-and-link-grants) before navigation.
The lookup must prepend only its missing address and reveal that location,
retaining every other world value. A missing-address case also checks that Enter
and typing leave an underlying UserID form unchanged.

Mission Reply/Send exercises the empty-receiver retry before a correct deferred
claim. Finance, Status and employer mail present the committed payment, difficulty
score and -30 moral result. The canonical world retains one lives-ruined increment
and the NPC caught effects. The selected custom generator pays 777 credits and
Contact splits the odd amount into two 388-credit payments. Its selected reset
rule recurs after 1800 seconds instead of the default 28800. Its selected
Log Undeleter requires two units instead of 60; the same rendered workflow and
whole-world recovery checks cover both providers. C++ UI flow is unchanged.
The reward and recurring phase both survive reload.

Uninterrupted execution is compared with fresh processes from accepted, queued
and paid checkpoints, each continuing through two further security-reset
boundaries. Complete state records retain RNG, queue payloads, event sequence,
progress, money, accounts, messages and actors. A catalog-only replacement changes
the restored description without changing the outcome. Input checkpoint bytes
and modification times remain unchanged. The notification date, rather than the
late dispatch clock, owns each successor's phase.

These local macOS checks use synthetic assets and controller captions. They do
not establish retail visual parity, physical input, audible output, earlier
career progression or arbitrary-network recovery. Remaining mission families
stay in [the mission plan](../MISSIONS_PLAN.md).


## Selected completion candidates

[evaluateAccountChangeMission](../../src/game/account_change_mission.cpp) and
[the default Lua query](../../packs/hacker-elite/src/game/missions/account_change_mission.lua)
implement the recovered completion predicate independently of mail publication.
C++ validates captured references, signed facts and complete bank values. It
exposes originals with physical slots and nullable-field masks; Lua chooses
matching, malformed-fact outcome, wrapping fallback and retry precedence. Each
call activates the selected provider afresh through ContentSet::activate.
[The pack contract](../content/record-missions.md#account-change-mission-completion-candidates)
defines the registered query and host operations.

The [focused check](../../tests/account_change_mission.py) compares 675 cases
against a separate byte/decimal and modular-integer oracle. It covers either-side
originals, visible/original differences, null/empty fields, holes, early matches,
balance-only completion, signed extremes/overflow, aliasing, full banks and a
maximum-size field. Custom replacements separately change missing-fact/success
policy and prove fresh VMs. Invalid inputs, forbidden/load-phase hosts, unknown
results, runtime/instruction failures and cancellation reject safely. Complete
input snapshots remain unchanged. These local macOS checks do not exercise saved
type-7 objectives, live settlement, investigation publication or paid gameplay.

## Typed objective persistence

[SessionMission](../../src/game/session_state.h) owns the query's same typed
AccountChangeObjective. Body 29 stores it on player assignments, board offers
and NPC queues. The [codec](../../src/game/session_record.cpp) maps the native
five completion values to signed fields and shared bank/number references;
[the storage contract](../content/record-missions.md#account-change-objective-storage)
defines the standalone format and integrity bounds. It is not a retail save import.

References resolve canonical hosts and the mission's target agrees with its
source bank. Current account existence/balances are not reconstructed during
decode, and same-reference/zero/signed values are retained. Earlier bodies reject
type 7 and preserve their existing facts without Lua, RNG or writes. All owners
share typed mission validation, the global mission counter and world guards.

The record contract covers exact round trips, original-query continuation,
missing financial facts, malformed fields and body-28 preservation. Storage
checks cover failed/stale writes, slot alternation, player/NPC/offer payloads and
fresh processes. Independent CLI input preserves exact state under a replacement
query that errors if activated, and inspection retains bytes/mtimes. Invalid
higher-generation fields or future versions do not fall back to an older slot.
Stored typed type-7 offers now use the selected automatic/Contact admission
mechanism described below. Negotiation changes terms; source transfers and
deferred investigations retain their separate owners. No new Lua
authoring host, feature, VM contract, provider or catalog is added by storage.

## Standalone ownership and implementation order

The completion query, typed persistence and Player settlement candidates are
implemented. Scheduled NPC type-7 attempts now execute through checked publication.
Default generation and generated paid UI continuation are implemented.
The ownership boundary is:

- Lua owns type-7 generation, terms, account choices, captured balance policy,
  original-evidence matching, balance fallback, retry result, -10 moral delta,
  investigation admission and gameplay timing. A separate
  `org.hackerelite.base:missions.account-change` query keeps type-3
  `missions.financial-query` semantics intact. Default/custom rules must activate
  through the same ContentSet API.
- C++ owns canonical endpoint lookup, raw original-log snapshots, signed-value
  integrity, checked settlement/publication, scoped bank authority, transfer
  dialog flow and save encoding. Captured references and signed balances/amount
  need typed state; reply captions and Lua VM locals cannot own the objective.
- English catalog IDs belong under `missions.account-change.*`, with separate
  semantic mail retry IDs for no transfer and wrong amount. Narrative source,
  destination, owner and amount use named arguments; bank/account identities
  remain protocol values.
- The read-only evaluator, typed persistence and scoped Player settlement
  candidates are implemented. [Transfer-form recovery and candidate checks](financial-missions.md#player-settlement-and-transfer-controls)
  retain the native editable source and actual Player identity. Scoped session
  authority binds selected access/Proxy rules, and the customer form now presents
  default/custom transfers with exact input and saved continuation.
  [Deferred typed claims](#deferred-player-claims) now integrate selected
  money-transfer investigations and completion atomically. Typed offers use
  ordinary automatic/Contact admission and [default generation](#selected-ordinary-generation).
  [Generated paid UI continuation](#generated-paid-ui-continuation) checks both
  admission paths through saved transfers and rewards.
  [Scheduled NPC attempts](npc-trace-publication.md#npc-bank-transfer-attempts) now
  compose bounce evidence, selected settlement and this investigation factory using
  the existing typed queue objective.
- Default arithmetic/order/evidence vectors must be independent of the shipped
  rule. Cover either-side originals, missing/malformed facts, substring and
  decimal equality, balance-only completion, aliasing, signed overflow, retry
  precedence, generator stores/rounding, Player/NPC investigation gates and late
  failure. Custom replacements retain separate outcome checks. Generated paid
  default/custom jobs now have recurring rule/catalog and exact saved UI
  continuation below; profile inspection remains read-only.

This is native decompilation, disassembly, constant-data and current-source
mapping evidence with query, persistence, settlement, admission and claim checks.
Player mail and admission now consume typed type-7 objectives; default
generation still excludes type 7. Scheduled NPC
attempts execute saved typed type-7 heads and their money-transfer consequences. Scoped transfer
controls are available independently of type-7 mission rewards/investigations.
It does not establish native execution,
standalone gameplay, visual/audio parity or another platform's behavior.

## Deferred Player claims

Read-only reinspection on 2026-11-19 retained the pinned binary and revision
above. IsMissionComplete_ChangeAccount at 0x08130fa0 resolves both accounts,
tests original evidence or captured balances, then calls MissionCompleted or
MissionNotCompleted. MissionNotCompleted at 0x0812f380 appends exactly two
newlines and THIS IS AN AUTOMATED RESPONSE.  PLEASE DO NOT REPLY. to its supplied
reason, uses subject Mission NOT completed and sends to the submitting Player.
MissionCompleted at 0x0812f480 sends its success response, applies full/half/no
remaining payment, changes Player Uplink/Neuromancer scores and dispatches the
consequence before hiding links and requesting success audio. The type-7 moral
delta remains the -10 table value recovered above. MissionCompleted_ChangeAccount
at 0x08122240 bypasses the NPC chance draw for the actual Player, resolves both
account endpoints and calls the existing money-transfer factory even when the
predicate completed through balances alone.

[The mail contract](../content/mail.md#account-change-completion-mail) defines
world-mail-v13 independently of the native function layout. C++ supplies lazy
delivery-time balances and original-only account projections; Lua retains the
description match, selected predicate, retry, payment/status, scores and
consequence order. mail.incomplete.not-transferred and
mail.incomplete.incorrect-amount own the exact reason/suffix text. The explicit
transfer_consequence operation applies current private payment/rating effects
before the selected factory, while the captured assignment and displayed link
still exist. It runs before hiding/removal. Nested failure cannot be swallowed
with pcall to consume a queued claim. The checked world publisher commits all
effects and labels actual investigation creation/decline through tracing v1.
Legacy host sets remain unchanged. Runtime v265 records the new VM surface;
base 0.1.0 and save body 58 are unchanged.

[account-change-mail-contract](../../tests/account_change_mail.py) uses authored
assigned jobs and canonical bank accounts. It suppresses unrelated startup
generation and postpones other recurring events, retaining the default
predicate/factory body. It checks either-side original evidence, forged visible
values and deleted-visible originals, balance fallback,
both retry reasons, unmatched descriptions, full/odd-half/already-paid rewards,
-10 moral changes and exact factory offer/RNG composition without an NPC gate.
A direct callback assertion checks payment/ratings before consequence and link
hiding/removal afterward. Independent custom predicate and declined-factory
cases retain selected behavior. Custom consequence omission adds no default
request, and ordinary abandonment creates no investigation. Query/late consequence failures, caught nested
errors and stale publication retain the queue and original world. Fresh processes
replay saved queued claims into byte-identical worlds, and tracing disabled/enabled
runs agree. Diagnostics retain the captured source bank even when another link
precedes it. Opening and continuation preserve source profile bytes/mtimes.
The [generated paid UI journey](#generated-paid-ui-continuation)
covers recurring default/custom play separately.

### macOS account-change claims after reload

Windowed macOS 1.6.9 replay `route-1x59ovaj` started from a private seed-7
profile. The compiled type-7 factory at `0x100104580` issued a 2,000-credit
transfer objective. The probe moved the offer from the board to the Player's
assignments and delivered each reply through `Message::Send` at
`0x10013b8d0` and `Person::Update` at `0x10013d690`. The type-7 evaluator
at `0x100110a50` first sent the no-transfer reply. After a native one-credit
transfer at `0x1000d78e0`, it sent the incorrect-amount reply. Both saved
attempts retained the assignment and the Player's 3,000 credits. The first
macOS retry spells “occurred” with two r's. The pinned Linux retry uses the
spelling documented above.

Another process reopened the partial transfer and ran the exact 2,000-credit
transfer through the same original function. The probe restored the two
account balances to their captured starting values before saving, so the
balance predicate could not satisfy the claim. The next process reopened the
exact receipt and submitted the claim through the same mailbox. The compiled
receipt query at `0x1000d7e30` accepted it. Completion paid 12,300 credits,
changed the Player scores by +7 Uplink and −10 Neuromancer, retired the
assignment, and generated one priority type-6 investigation with the source
bank and destination owner. A fifth process reopened the 15,300-credit
balance, both retries, the completion mail and the same investigation.
Addresses refer to `/macOS/Uplink`, Ghidra revision
`1792887617858:aebc3458:3`.

## Automatic and Contact admission

Read-only reinspection on 2026-11-19 retained the exact program and saved revision
above. BBSScreenInterface::AcceptClick 0x0808b7f0 checks Contact-only acceptance,
the type-6 PLAYER exclusion and acceptance rank before Agent::GiveMission
0x08101cf0. It has no type-7 exclusion. GiveMission appends the assignment, applies
signed-truncating half/full advances for payment status 1/2, then grants links
and codes without checking or performing the account-change objective.
BBSScreenInterface::ContactClick 0x0808b580 checks the viewing rank and the same
type-6 exception before opening Contact. ContactScreenInterface::AskQuestion
0x08094380 case 6 calls GiveMission and removes the same available mission.
The [common admission evidence](mission-board.md#automatic-admission) owns the
rank, negotiation, display and assignment-order details.

The [automatic](../content/missions.md#automatic-admission) and
[Contact](../content/mission-contact.md#contact-eligibility-and-negotiation)
contracts now admit known stored type-7 offers through the existing selected
rules and checked assignment publisher. C++ retains the complete typed objective
and identity; Lua owns rank decisions, negotiation and advances. No new host,
catalog, state schema or numerical rule is introduced. Base 0.1.0, runtime v265
and body 58 are unchanged. Default generation remains separate.

[account-change-mail-contract](../../tests/account_change_mail.py) now includes
automatic full/odd-half/already-paid terms and negotiated half-upfront offers.
Independent custom board/Contact providers change the advance and negotiated
amount through the same APIs. Captured-objective edits reject both stale command
paths without payment or grants; consumed commands reject replay. Each accepted
job retains its objective and existing source credential, then authenticates to
the source bank and executes the actual NPC-to-NPC transfer as Player. Saved
queued claims continue into remaining payment, -10 moral change and the selected
bank investigation in a fresh process. Tracing modes agree on complete state/RNG.
The unit Contact check also confirms that opening has no persistent effect and
that an available typed job can agree with full-upfront terms. These authored
offer/session checks are complemented by [default generation](#selected-ordinary-generation)
and the generated paid UI continuation below. Physical input, audible output
and original-game board admission remain unverified.

The [generation contract](../../tests/account_change_generation.py) reopens
copies of the same default offer with different viewing and acceptance ranks.
At the viewing threshold, automatic admission declines and Contact can agree
to the original offer. A second copy uses Accept at the acceptance rank. Both
assignments preserve the generated ID, terms, and source link after reopening,
with the captured bank accounts and Player money unchanged.

## Generated paid UI continuation

Fresh read-only recovery of IsMissionComplete_ChangeAccount and
MissionCompleted_ChangeAccount retains the same native evidence/revision above.
[account-change-journey-contract](../../tests/account_change_journey.py) now uses
the existing Desktop controllers to obtain an ordinary type-7 assignment from
scheduled generation. An independent rational/binary80 model chooses the first
native bank/account/amount/payment/RNG vector. The default uses automatic
admission; the custom parent uses Contact and all three generated answers.

Actual Password Breaker discovery, customer login and Proxy Disable work precede
the customer transfer controls. A claim before any transfer displays the native
not-transferred reply. A one-credit partial transfer changes both accounts and
produces the incorrect-amount reply. The full requested transfer then appends
real original receipts and completes through deferred Send. Player money remains
unchanged during the NPC-account transfers. Payment, difficulty score and -10
moral change publish with the bank investigation, captured receiver, numeric
source credential and NPC priority. Finance, Status, employer mail and generated
mission/Contact terms display the resulting values through unchanged C++ UI.

The selected custom recurring parent generates type 7, pays 777, requests 750
and uses a 30-minute cadence. The default retains native selection and its
12-hour cadence. Both continue over due boundaries until two further offers
are generated, with intermediate complete stored worlds, RNG and event order
compared. Separate processes resume accepted, partially transferred and paid
checkpoints. Reloading an English catalog changes the retained description
without changing the captured objective or gameplay identity. Replay saves go
to copied stores so save generations also agree; original checkpoint bytes and
mtimes remain unchanged. Tracing off/on produces identical complete results,
with one committed investigation record per completion and no credential or
owner-name disclosure.

This synthetic macOS fixture starts at eligible rank 10 with installed tools,
known NPC bank accounts and discovered relays. It suppresses startup offers and
postpones NPC uptake, expiry, interest and security sweeps. The world clock is
held during tool/dialog presentation and advanced at controlled dispatch dates.
It does not replay earlier career progression, trace capture during tool work,
investigator uptake, native execution, physical input or audible/retail rendering
parity.
