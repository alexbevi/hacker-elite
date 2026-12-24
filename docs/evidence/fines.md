# Fine missions and legal deadlines

## Identity and scope

Read-only recovery on 2026-11-18 uses `/Users/alex/Uplink.gpr`, program
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base `0x08048000`, imported SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Responses retain revision `1792877132011:770c9b27:4`, unsaved false. No native
execution or database mutation was performed. This records the fine prerequisite
for [complete caught effects](caught-legal-events.md). The storage mapping below
is implemented separately from the native observations. Software-overdraft
assignment, saved Player-fine opening and supported saved type-6 caught fines are
implemented. Active tracing now composes the same selected caught phases.
[Earned primary-account payment](#earned-primary-account-payment) has default/custom
saved UI checks. [Earned expiry](#earned-unpaid-fine-expiry) covers the unpaid
daily path, saved warnings and terminal UI. [Earned abandonment](#earned-fine-abandonment)
covers confirmation, failure mail and saved legal follow-up.
[Additional-account payment](#earned-additional-account-payment) now has saved
UI checks. [Additional-account failure](#earned-additional-account-failure) now
covers saved expiry and abandonment. Active expiry/failure evaluation after
reload remains open.

| Qualified function | Address | Contract |
| --- | --- | --- |
| ConsequenceGenerator::CaughtHacking | `0x08122ff0` | Player-only fine creation under action bit 4, followed by code changes for every actor. |
| Person::ChangeBalance | `0x08164610` | Player overdraft fine after a negative debit leaves the selected account negative. |
| MissionGenerator::Generate_PayFine | `0x08135b10` | Type-20 assignment facts, destination selection, display text and creation-date draws. |
| WorldGenerator::GetRandomComputer | `0x0815a0d0` | Filtered computer selection or dynamic computer generation. |
| Computer::SetIsTargetable / SetIsExternallyOpen / SetIsRunning | `0x08109a10` / `0x08109a30` / `0x08109a50` | Write independent flag bytes +0xb4/+0xb5/+0xb6. |
| WorldGenerator::GenerateComputer / GeneratePublicBankServer | `0x0815a050` / `0x08157500` | Type-8 fallback creates an empty bank and its screens. |
| BankComputer::BankComputer / BTree<BankAccount*>::BTree | `0x081096f0` / `0x081097d0` | Empty account tree and constructor RNG draw. |
| World::CreateComputer | `0x08170b00` | Insert by raw computer name and attach its location; no account creation. |
| BankComputer::GetRandomAccount | `0x08109090` | Account-tree selection, null for an empty bank. |
| BTree<Computer*>::PutData | `0x08172aa0` | Insert using strcmp, descending left for less-or-equal. |
| BTree<Computer*>::ConvertIndexToDArray / RecursiveConvertIndexToDArray | `0x081628c0` / `0x08162840` | Root, left, right name-index conversion. |
| Agent::GiveMission | `0x08101cf0` | Append assignment; conditional advance and mission-owned grants. |
| LList<Mission*>::PutData | `0x081023d0` | Delegates directly to PutDataAtEnd. |
| Mission::Mission | `0x08105ae0` | Embedded constructor creation date and empty grant containers. |
| Mission::SetCreateDate / SetDueDate | `0x08104d60` / `0x08104cf0` | Copy creation date / allocate and copy optional due date. |
| MissionGenerator::IsMissionComplete_PayFine | `0x081300f0` | Receipt predicate, linked-account fallback and confirmation reply. |
| BankAccount::HasTransferOccured(char*, int) | `0x08107e30` | Original incoming receipt scan by exact amount/name. |
| BankAccount::ChangeBalance / AccessLog::AccessLog / SetProperties | `0x08107ff0` / `0x0811b2b0` / `0x0811aef0` | Current balance-change logs have type 1 and null data2/data3; only data1 receives the description. |
| MissionGenerator::IsMissionComplete | `0x081325e0` | Type-20 dispatch to the fine evaluator. |
| Person::Update | `0x08163a20` | Incoming Player confirmation, assignment scan and completed-assignment removal. |
| NotificationEvent::ScheduleStartingEvents | `0x0816b5a0` | Initial due-check notification phase. |
| NotificationEvent::CheckMissionDueDates | `0x0816c4c0` | Player due scan and previous-deadline daily recurrence. |
| Agent::CheckMissionDueDates | `0x08100be0` | Strict expiry and fine-specific failure path. |
| ConsequenceGenerator::DidntPayFine | `0x08122b80` | Ordinary seizure/arrest requests with copied reasons. |
| MissionGenerator::MissionFailed | `0x0812f100` | Distinct explicit failure/abandonment effects. |

## Caught trigger and assignment

CaughtHacking performs its immediate counter/criminal/rating prefix, bit-1
disconnect/reset and bit-2 warning/code change before testing bit 4. For raw
person name PLAYER, bit 4 computes `(company.size / 10 + 1) * 1000`, formats the
offence using the caught computer's raw name, advances the current date by
10,080 minutes, then sets the resulting calendar day to midnight. It passes
that amount, date, company and offence to Generate_PayFine and gives the result
to Player. The following code change runs for every actor, independently of
bit 2. Legal request bits 8/16 follow it. Preserve the native signed-32 arithmetic
and independent calls; do not clamp amounts or coalesce password draws.

The offence is `Our system security agents have caught you making unauthorised
access to our computer system %s.` in a checked 192-byte buffer. The generator
does not independently derive the caught computer or offence.

Generate_PayFine first calls GetRandomComputer(8), then GetRandomAccount on that
bank, asserting both resolve. It captures:

- Mission type 20, separate from type-7 account-change work.
- Completion target equal to the person's raw name, replacing PLAYER with the
  current Player handle. The checked temporary buffer holds at most 63 bytes.
- Completion data1 as `bank-IP account-number`, data2 as the signed decimal fine
  amount, and null remaining completion fields.
- A copied due date, raw employer company and `internal@<company>.net` contact.
- Payment amount 0/status -1, difficulty 0, minimum rating 0 and acceptance 0.
- Description `Pay a %dc fine`, short details equal to the supplied offence and
  full details containing that offence, destination bank/name/IP/account, amount,
  long-form due date, transfer instructions and the confirmation-mail address.

No mission link or code is added by this generator. GiveMission appends to the
assigned list. Its advance-payment branches apply only to payment status 1/2,
so the fine's -1 does not credit Player. Its normal link/code loops see the
constructor's empty containers.

After selecting bank/account and constructing text, the generator always draws
R(96) hours and R(60) minutes and subtracts them from a copied current date.
Those draws occur even while the game runs. SetCreateDate uses that backdate only
when Game::IsRunning is false. Otherwise the embedded Date constructor value
remains, including year 1000, rather than the current or backdated world date.
[Calendar recovery](game-calendar.md) establishes that constructor representation.
Current standalone assignments do not store an offer creation date. Adding a
fine must not invent a board offer or a current-date assignment field to account
for these otherwise-discarded draws.

Person::ChangeBalance is the other recovered caller. It first resolves the
person's current linked account and applies BankAccount::ChangeBalance. Only a
negative debit with a negative resulting balance reaches the fine branch, and
only when the Person pointer equals World::GetPlayer. It resolves the debited
bank's owner company, constructs the overdraft offence with bank name and account
number, and supplies amount 500 and current date +10,080 minutes normalized to
midnight. It gives that fine to Player. This confirms that destination generation
is shared while amounts and offences belong to the trigger. The overdraft caller
now has the private candidate below; live purchase/financial publication remains
separate from the caught caller.

### Player balance-change candidates

Read-only follow-up on the pinned Linux program retains revision
1792877132011:770c9b27:4, unsaved false. Person::ChangeBalance at 0x08164610
resolves list entry current_account at Person+0x100, then calls
BankAccount::ChangeBalance at 0x08107ff0 before testing the signed amount and
new balance. The account method wraps the 32-bit balance at +0xcc, then appends
type 1/source unknown/owner account-name/suspicion zero with the supplied data1
and null data2/data3. A null description instead stores Unknown. Zero changes
still append a pair. Missing selected references/accounts assert or abort.

SWSalesScreenInterface::AcceptClick at 0x080b5770 checks Person::GetBalance
before installing the purchase, then debits through Person::ChangeBalance.
The total and the current debit are separate observations. A sufficient total
can therefore leave the current account negative and create the overdraft fine.
Software purchase preparation now composes this selected balance candidate after
delivery. Checked publication includes the current debit, paired log, fine,
mission ID and RNG, with Desktop notification/Finance preflight. Known additional
Player accounts now open and select through Finance; earned additional-account
payment now has its saved UI check below.
Automatic Accept and Contact agreement now compose this same operation between
assignment and grants. The [assignment mapping](mission-board.md#automatic-admission)
records native order, the private offer-move adaptation and independent checks.
Deferred rewards now use the same selected operation at each pay call. The
[mail mapping](mission-mail.md#test-file-acceptance-and-effects) records payment,
completion/RNG order, returned child balances and atomic queue/reply publication.

preparePlayerBalanceChange implements one owned current-account change/log
candidate and activates selected player.balance-change for the consequence.
The Lua provider owns the predicate, 500 amount, midnight deadline and offence
key; C++ owns wrapped mutation, paired recipe storage and child factory/assignment
composition. Source metadata is resolved only when a fine is requested. Catalog
descriptions are the explicit API boundary; native raw/null descriptions remain
unexposed. Input state, other owners and queues remain intact on failure. Saved
candidates use existing log/fine shapes, not a new selector or live account UI.
The [canonical API](../content/financial-world.md#selected-player-balance-changes)
and [focused check](../../tests/player_balance_change.py) describe default versus
custom consequences, the independent child RNG oracle and rollback boundaries.
The [purchase check](../../tests/software_market.cpp) covers native aggregate
affordability with a current-account debit in an authored additional-account
world, separately from custom single-account overdraft eligibility. The
[controller check](../../tests/software_market_page.cpp) exercises the custom
eligibility through Internal Services, fine notification publication, failed
notification rollback and saved reopening. These synthetic paths do not close
additional-account live opening or earned fine payment/failure UI acceptance.

## Destination order and missing-bank fallback

GetRandomComputer asserts the global computer-name tree is nonempty, converts
its index to an array, then retains entries whose type bitmask intersects 8,
targetable and running flags are true, and raw owner differs exactly from
Government. It draws once over the retained array and resolves that computer.
The qualified setters prove targetable at +0xb4, external openness at +0xb5 and
running at +0xb6. GetRandomComputer reads +0xb4/+0xb6 and skips +0xb5. This corrects
the earlier openness interpretation: a closed, running, targetable bank remains
eligible; an open, untargetable bank does not. No access/Proxy policy is implied
by selecting the destination.
Use the native tree conversion order, not sorted addresses or bank storage order.
CreateComputer inserts under the raw computer name. PutData uses strcmp with
less-or-equal descending left. RecursiveConvertIndexToDArray appends the current
key, recursively visits left and then continues right. Unique standalone names
remove the equal-key case. CompanyWorld's persisted provider append order supplies
the standalone insertion sequence; reconstructing its tree is an explicit mapping,
not a claim that standalone startup created the native world's full cohort/order.

If the filtered array is empty, it calls GetRandomCompany and then
GenerateComputer(company, 8), returning the new computer. It does not silently
decline, choose a closed bank or reuse an ineligible primary account.

GenerateComputer dispatches exact type 8 to GeneratePublicBankServer. That
generator creates a BankComputer, sets its type/name/owner/address/security,
constructs its screens and registers it through World::CreateComputer. None of
these steps creates a BankAccount. The BankComputer constructor initializes the
account BTree to empty and consumes one R(999999) constructor draw. The
registration function only inserts the computer and attaches its location.
The generator's Create New Account dialog is a screen definition, not an account
creation call. Full decompilation of the bank generator shows no indirect calls
or account-tree insertion; the constructor and registration also add no accounts.

Consequently this fallback returns an empty bank. GetRandomAccount returns null
and Generate_PayFine reaches its account assertion. There is no successful native
fine to admit after an empty eligible-bank pool. The standalone mapping is
preparation failure with complete rollback, including temporary births and RNG;
it must not fabricate an account. General bank generation remains a separate
world capability, rather than a prerequisite for a successful fine on this
native failure path.

GetRandomAccount converts the selected bank's account tree to an array and draws
over it when nonempty. An empty bank returns null, which the fine generator
asserts. The default uses the [scaled selector](financial-missions.md#financial-account-selection)
for both bank and account positions in the captured pools.

## Confirmation and original receipts

Person::Update processes one incoming message for a non-PLAYER person. For a
PLAYER sender it scans Player's assignments, matching the receiver's raw name
against mission contact and requiring the description substring in the message
body before calling the family evaluator. IsMissionComplete dispatches type 20
directly to IsMissionComplete_PayFine. A true result removes and destroys that
assignment. This caller increments its list index after removal, unlike the due
scan below; the existing mail contract owns that traversal behavior.

The fine evaluator parses the captured destination reference and signed amount,
resolves the destination account and asserts it exists. It first queries the
captured completion-target name. Only if that fails and the captured name equals
the current Player handle does it traverse Player's linked-account list in its
saved order. It skips references whose accounts no longer resolve and queries
each resolved account's actual owner name. It stops on the first matching receipt.
Do not require linked-account facts before the initial query has failed.

HasTransferOccured scans populated physical slots of the destination account's
**original** log array at account+0xe8, in ascending slot order. Only type-7 logs
participate. Each encountered type-7 log must have nonnull data2 and data3 before
comparison. data2 must equal the signed decimal amount string exactly and data3
must equal the queried payer name exactly. A match returns immediately, so later
malformed rows are not visited. There is no sum, timestamp cutoff, receipt
consumption, data1 check or log-owner-field check. The
[shared log layout](financial-missions.md#statement-and-transfer-dependencies)
proves original versus visible storage independently of these comparisons.

Both outcomes send a reply to the original message sender from the receiving
person. Paid replies use subject `Fine paid`, include the short offence details
and return true. Unpaid replies use `Outstanding fine still not paid`, include
the offence and a request for payment, and return false. This path does not invoke
ordinary mission rewards. A receipt without the required confirmation mail
therefore leaves the fine assigned.

## Daily due checks and explicit failure

ScheduleStartingEvents inserts notification types 1, 2, 3, then 4 at the current
world date. Type 4 calls CheckMissionDueDates only for Player, then schedules the
next type-4 notification at its **previous event date +1,440 minutes**. It is not
an Agency update or a per-frame fine poll. Standalone startup/missing-history
policy still needs an explicit mapping because full native warm-up is absent.
[Storage](#saved-daily-phase) preserves known and unknown history separately.

Agent::CheckMissionDueDates visits assigned missions in list order. A nonnull due
date expires only when current world date is strictly after it. Type 20 directly
calls DidntPayFine, destroys the mission and removes it, correcting the index
after compaction. Other families call MissionFailed with `Time has run out.`.
The fine due path does not inspect receipts or invoke generic failure mail/rating
effects first. Confirmation must remove the fine before this scan.

DidntPayFine parses the stored signed amount and uses **current processing time**,
not the expired mission deadline. It requests a warning at now+178 minutes before
the terminal at now+180 minutes:

- PLAYER captures raw name PLAYER, the current gateway ID and reason
  `For refusing to pay a <amount>c fine.\n` in a SeizeGatewayEvent.
- Another person receives an ArrestEvent with that reason followed by
  `Send to jail for <amount / 1000> years.\n`, using signed integer division.
  It does not call SetIP, retaining a null captured address.

These use the existing [ordinary legal execution](caught-legal-events.md#warning-and-due-execution)
mechanisms, including independent warning copies and gateway-ID-bound seizure.

MissionFailed is a different path. It first changes Player's Uplink score by
`difficulty * -2`; for type 20 it then calls DidntPayFine and sends Player the
`Failure to pay fine` message from the employer. Default fine difficulty is zero.
AbandonClick (`0x0807c890`) uses MissionFailed, so it must not be substituted for the
direct overdue path or suppressed because its score delta is zero.

### Daily checks with assigned fines in macOS retail

Windowed macOS 1.6.9 used the same executable as the
[opening trace](session-start-date.md#comparing-breach-checks-deadlines-and-monthly-notices).
The controlled replay loaded a copy of the seed-123456 first save, kept its
undated onboarding assignment, and used the native fine generator
`0x10010e480` and assignment routine `0x1000ce960`. The replay set the world
clock and queued a type-4 notification at 17 March 2010 09:00:00 before the
profile's existing events. It used the native scheduler `0x1001427f0`,
type-4 handler `0x100143fe0` and Player due scan `0x1000d0a10`.

| Scheduler update | Assigned fines | Result |
| --- | --- | --- |
| 17 March 09:00:00 | 1,000c due at 08:59:59, 2,000c at 09:00:00, and 3,000c at 09:00:01 | Notification stays queued. All assignments remain. |
| 17 March 09:00:01 | Same three fines | Both adjacent overdue fines are removed. The 3,000c fine survives at exact due-date equality. The next check is 18 March 09:00:00. |
| 18 March 09:00:01 | Run containing only the 3,000c fine, retained across the first check and reload | The fine is removed. The next check is 19 March 09:00:00. |

The two expired fines queued warnings at 11:58:01 and seizures at 12:00:01
in assignment order within each tied deadline. Each warning retained its
matching seizure amount and terminal date. The single-fine run queued its
pair at the same times on 18 March. The onboarding assignment, account
balance, scores and inbox count held through both runs. Save and reload
preserved the surviving assignments and queue before and after dispatch.
The replay used staged dates to isolate the scheduler and stopped before
legal execution. Only fines in the replay had assigned deadlines.

#### Tied daily checks

A windowed macOS 1.6.9 probe staged two type-4 notifications with the same
deadline in a copy of the daily-check profile. Both survived save and reload
and waited at equality. One second later, the first scan removed the two
overdue fines in assignment order. The remaining fine was at its exact due
date and survived both scans. The undated onboarding assignment, balance,
ratings and inbox count were retained.

The two expired fines produced two warnings and two seizures in the same order
as the single daily check. Both type-4 callbacks scheduled a successor one
day from their own stored deadline. The successors, remaining assignments and
all four requests survived a final reload. The two scans used no RNG. The
probe stopped before the legal requests became due.

The macOS type-4 handler and Player scan are `0x100143fe0` and
`0x1000d0a10` at Ghidra revision `1792887617858:aebc3458:3`. The Linux
`NotificationEvent::CheckMissionDueDates` and `Agent::CheckMissionDueDates`
are `0x0816c4c0` and `0x08100be0` at revision
`1792877132011:0c9fe5fc:3`. The standalone dispatch fixture checks assignment
order, the exact legal requests and both successor insertion IDs for the
two-event batch across a saved boundary.

### Confirmation and expiry on the same reopened tick

Ghidra Linux x86 revision `1792877132011:0c9fe5fc:3` confirms that
`World::Update` (`0x081702f0`) calls the person tree before the scheduler.
`Person::Update` (`0x08163a20`) passes a matching reply to the fine
evaluator (`0x081300f0`), then removes the assignment on a paid result.

A windowed macOS 1.6.9 probe staged a 500-credit fine before a due
daily notification, sent its confirmation, and saved and reopened
before delivery. It repeated the setup without paying. The paid branch
used the native transfer at `0x1000d78e0`, and both used the native
message send at `0x10013b8d0`. The first stock `World::Update`
(`0x10014be20`) advanced the date one second past the check deadline
and ran the recipient sweep and scheduler in that update.

The paid reply removed the fine before the due check and left no legal
request. The unpaid reply left the fine for the due check, which removed
it and queued its warning and seizure. The daily check recurred from
its prior deadline in both cases. Neither update changed the Player's
balance or scores. The final reopen retained the assignment removal,
reply count and event queue. The probe used staged dates and called the
world update directly, outside the UI frame.

The standalone `fine-confirmation-contract` covers both outcomes after
loading synthetic saves with a queued confirmation. It checks same-tick
mail consumption, assignment removal, bank state and successor deadlines,
then saves and reopens the resulting world.

## Standalone fine storage

A read-only follow-up at the same pinned identity/revision rechecked
Generate_PayFine (0x08135b10), Mission::SetDueDate (0x08104cf0) and
IsMissionComplete_PayFine (0x081300f0). The completion reference/amount/name,
independently copied due date and short offence are stored facts, distinct from
full display instructions or current account/name observations.

Body 47 now maps these facts to FineObjective on the common SessionMission owner.
The destination bank/account is typed; payer preserves the native completion
name; amount stays signed int32; dueDate stays nonzero uint32; offence is a captured
SessionText recipe. SessionMission.target remains the destination host to preserve
the existing standalone host-reference invariant. Native target name therefore
maps to fine.payer rather than overloading that host field. This is an explicit
standalone data mapping, not a change to the recovered native predicate.

Player assignments, offers and NPC queues use the same strict codec and value
equality. Known host references are required, but no current account or payer
resolution occurs. Past deadlines, signed extremes and captured names that differ
from the current handle survive read-only inspection and resaving without rules,
RNG, receipt checks or event creation. Older bodies acquire no fine. Native
payment/difficulty/grant defaults belong to the Lua factory below, not schema constants.
The [save contract](../content/sessions.md#saved-fine-objectives) owns the shape.

Live opening permits assigned Player fines without regeneration. Fine offers
and NPC queues remain gated, as does automatic/Contact fine admission. Software
overdrafts use direct selected factory/assignment composition. Explicit
abandonment is implemented below.
These gates preserve files, accepted state and healthy rule ownership. Checks cover
strict wire failures, all mission owners, complete-world guards, alternate slots,
changed-provider inspection with an erroring mail script, and fresh-process
resaving. Software purchase checks cover a live overdraft fine and saved
continuation; full earned payment/failure UI and physical parity remain open.

## Selected fine generation

missions.fine now prepares one typed mission and resulting RNG through the same
ContentSet activation path for default and replacement providers. Its request
captures a canonical payer, employer company, signed amount, due date and offence.
The parent owns assignment, nextMissionId and RNG publication together. Generation
does not create an offer, grant credentials or links, credit money, start a daily
event or publish a committed trace. Software purchase and supported
[saved type-6 caught effects](../content/npc.md#saved-trace-attempt-execution) are
live consumers. [Active tracing](connection-tracing.md#shared-active-caught-composition)
now uses the same selected assignment path.

The default reconstructs the name tree from the saved computer sequence, then
filters type bit 8, targetable, running and non-Government ownership. Account
selection uses FinancialBank's existing decimal-key preorder, including the
current-account alias. Both singleton selections draw. It maps raw PLAYER to the
registered handle, retains other names, and consumes the scaled R(96)/R(60)
draws confirmed in Generate_PayFine `0x08135b10`. The assignment retains its
due date. The rule emits payment 0/status -1,
difficulty 0 and empty grants. Empty eligible pools and selected empty/unknown
banks fail the whole private query. No fallback account or bank is fabricated.

The selected fine-mission-v2 host reads canonical targetability and removes the
former computer_open observation. Native policy stays in Lua; C++ validates and
captures the saved flag. The default/reference checks vary openness,
targetability and running independently, including all-closed and all-untargetable
pools. Custom providers and saved typed objectives use their existing owners.
A skewed 512-node insertion tree can require 130,816 comparisons. Lua obtains
raw-name ranks with the existing byte comparator, then inserts the
captured indices in their original order using those ranks. The resulting tree,
preorder and RNG are unchanged. The default keeps its existing VM budgets.

[The factory contract](../content/fines-and-investigations.md#selected-fine-generation) defines
the new modding API and its deliberate scope. Independent vectors cover raw-name
tree order, account preorder, eligibility, singleton/discarded draws, signed amount
and due extremes, captured Player/NPC payer names, private rollback, cancellation,
a world at the host limit, custom results and body-47 round trips. Fresh-process
inspection under an erroring replacement retains the saved mission/RNG and file
bytes without activating generation. These checks do
not establish caught composition, fine execution or interactive parity.

## Selected fine advances

The same pinned recovery of Agent::GiveMission (0x08101cf0) establishes append
before payment, signed division toward zero for status 1, full payment for status
2 and no payment for other statuses. Person::ChangeBalance (0x08164610) resolves
its saved current-account index, not the first ownership link. The standalone
[canonical current-account alias](../content/financial-world.md#financial-world-storage)
retains that value independently of the full ownership list. Native default fines
use payment 0/status -1.
Read-only reinspection on 2026-11-19 in the exact Linux reference retains
revision 1792877132011:770c9b27:4, unsaved false. GiveMission calls
Person::ChangeBalance for each selected advance, whose negative-change/negative-
result branch generates and assigns an overdraft fine before returning.
The [assignment contract](../content/fines-and-investigations.md#selected-player-fine-assignment)
introduces missions.fine-assignment as an independent selected command. The
existing fine factory and caught-response signatures stay unchanged.

C++ composes the factory result, assignment/identity/RNG and any requested advance
in one private world; Lua owns advance selection/amount. Advance descriptions use
the assignment provider's catalog authority and the existing type-1 current-account
history. This does not create an incoming transfer receipt. Advances now compose
preparePlayerBalanceChange after assignment, retaining wrapping arithmetic, zero
logs, selected overdraft terms and nested assignment effects in native order.
Every nested fine increases the assignment count before payment, so the existing
list/log/ID capacities bound custom chains. This is a standalone integrity bound,
not a native depth rule. Child errors reject the complete parent
with their typed reason. A later payment/provider failure also discards earlier
warnings, rotations and every generated assignment.
[Checks](../../tests/fine_assignment.py) cover default no-payment, factory terms,
independent assignment replacement, captured ownership, capacities, failures,
logging equality and saved continuation. The
[advance/balance check](../../tests/fine_advance_balance.py) uses an independent
oracle for signed terms, sequential fine draws and current-account log ownership.
It covers nested advances, capacity termination, typed child limits, rollback
and codec continuation. Default fines still request no payment.
Additional-account fine payment and failure now have their saved UI checks below.
Current-account selection now publishes through the checked Finance boundary.
These synthetic checks do not establish earned fine advances, physical input or
native gameplay parity.

## Selected payment predicate

A read-only follow-up at the identity/revision above rechecked
IsMissionComplete_PayFine (0x081300f0) and HasTransferOccured (0x08107e30).
The latter checks both nullable data2/data3 fields before the amount comparison,
even for an amount that would not match. Direct success stops before later rows
and before Player-handle or linked-owner lookup. Linked fallback uses actual raw
BankAccount owner names, not a login principal or display name.

The selected missions.fine-payment query implements only this receipt predicate.
C++ owns deferred immutable values, structural validation and failure propagation;
Lua owns matching, fallback order and semantic outcomes. Missing linked accounts
are skipped. Unavailable raw owner history is a separate standalone state and
cannot silently act like a missing account. The native account always has an owner.
The native destination-account and required-receipt-field assertion paths map to
Unsupported rather than a process crash or an invented paid/unpaid result.

After a complete unsuccessful initial scan, the default caches amount-matching
names instead of rescanning the immutable ledger for each alias. This deliberate
equivalent adaptation preserves malformed-row precedence and deferred lookup order
while fitting 4,096 physical slots and 256 links within the VM limits. It does not
consume receipts or apply a date cutoff. The independent test oracle retains the
literal repeated-scan algorithm and compares outcomes plus observation order.

[The query contract](../content/fines-and-investigations.md#selected-fine-payment-query) defines
the modding API. [Checks](../../tests/fine_payment.py) cover original/visible
disagreement, nullable fields, exact amount/name tokens, signed extremes, deferred
missing/unavailable facts, maximum bounds, private rollback, custom outcomes,
fresh activations, typed resource failures and cancellation. Primary-account raw
receipt history, software-overdraft admission and complete active/saved caught
publication are implemented. Primary-account payment UI acceptance is described
below; additional-account payment and failure are checked separately below. Selected due
processing and confirmation composition are described below. These checks do not establish interactive native parity.

## Queued fine confirmation

Read-only reinspection at the same identity/revision refreshed Person::Update,
IsMissionComplete_PayFine and the constructor/balance-change functions above.
The receiving person matches a PLAYER submission and description before querying
receipts. Paid/unpaid replies contain the short offence; successful removal has
no ordinary mission reward. The caller advances its index after removal, skipping
the adjacent shifted assignment. A receipt can satisfy a later confirmation again.

The [mail contract](../content/mail.md#fine-confirmation-mail) maps this flow to
world-mail-v10. C++ supplies deferred canonical bank/owner observations to the
existing selected missions.fine-payment predicate. The mail provider decides
matching, replies and removal. Provider failure or unsupported evidence discards
the complete private mail candidate; no native policy is reapplied in C++.

Current statement storage now retains independent catalog/raw visible and original
values through [body 50](financial-missions.md#current-account-paired-storage). Native
ChangeBalance constructs an AccessLog, sets type 1 and only fills data1. The
constructor clears all three data pointers; SetProperties does not fill them.
The adapter can therefore expose this subset's raw metadata with null data fields
without rendering descriptions or inventing incoming transfers. Raw original
receipts now pass through unchanged; visible-only receipt edits cannot satisfy
the query. This projection does not authorize current-account editing or transfer writes.

[Focused checks](../../tests/fine_confirmation.py) cover body/contact/sender/claim
gates, original evidence, malformed/unknown observations, lazy linked fallback,
paid/unpaid wording, no ordinary effects, adjacent removal, receipt reuse,
rollback, custom predicate replacement, typed failures and saved queued-mail
continuation. They do not establish assignment admission, daily expiry, live
payment, interactive UI or native execution parity.

## Caught fine assignment candidates

A read-only follow-up at the pinned identity/revision above rechecked
CaughtHacking (0x08122ff0), Generate_PayFine (0x08135b10) and Agent::GiveMission
(0x08101cf0). The fine follows bit 2's warning/code change and precedes bit 4's
unconditional code change. GiveMission appends the generated object before its
conditional advance-payment and grant loops. The default fine's status -1 and
empty grants make those loops inert. IMUL EAX at 0x0812378b multiplies by 1000
and retains the low signed 32 bits; the default Lua amount preserves that wrap.

Selected world.caught-response now owns amount/deadline/offence decisions and
the fine call's position among warnings and rotations. C++ invokes the selected
fine factory against the staged world, appends its result and advances the shared
mission ID and RNG together. Later factory/reset/provider failures discard all
earlier effects. The private phase emits no committed tracing output. Saved
type-6 attempts now compose prefix, supported connection teardown, response and
legal scheduling before checked publication. Confirmation and due checks retain
their independent owners. Active tracing now composes the same phases before
checked publication.

The [response contract](../content/security.md#caught-warning-and-code-change-candidates)
defines Player scope, catalog arguments and limits. Replacement factories with
payment status 1/2 now reach the independently selected advance policy above;
assignment, account/log effects and RNG remain one candidate.
The uint32 date bound is a standalone representation limit. Tests compare default
amount/deadline/destination/RNG and double-rotation order independently, then check
custom response/factory changes, multiple assignments, final/exhausted IDs, capacity,
missing banks, late failure, nested resource categories and fresh-process replay.
No native gameplay or interactive parity is established.

## Selected unpaid-fine requests

A read-only follow-up at the pinned identity/revision rechecked DidntPayFine
(0x08122b80), Agent::CheckMissionDueDates (0x08100be0) and
NotificationEvent::CheckMissionDueDates (0x0816c4c0). The due scan calls DidntPayFine
directly for type 20 before destroying/removing the assignment. It corrects the
index after removal. The notification schedules its successor from the previous
notification date, while DidntPayFine derives 178/180-minute requests from current
processing time. No receipt or account lookup occurs in that consequence function.

Selected missions.fine-failure now owns seizure/arrest choice, request dates,
reason keys and signed jail-year calculation. C++ captures canonical actor names
and the current gateway ID, validates typed values/catalog authority and prepares
only a private queue candidate. The arrest captures no address. Warning copies,
local handles and queue insertion share LegalEventRequests with caught legal
requests; this is a C++ mechanism, with no second rule after replacement.

The [authoring contract](../content/fines-and-investigations.md#unpaid-fine-legal-requests) defines
the new API. The default preserves the exact refusal/jail wording, signed values,
warning-before-terminal allocation and current processing-time deadlines. uint32
date overflow fails preparation without clamping or partial publication.
[Checks](../../tests/fine_failure.py) compare Player, Person, Agent and mailbox
requests, signed/truncation boundaries, null address, captured gateway extremes,
independent copies, equal-date custom ordering, late/budget/cancellation failures
and fresh-process NPC arrest execution under an erroring replacement request rule.
The latter proves that saved requests execute from captured payloads without
rerunning scheduling. The existing arrest-news rule maps an absent address to its
single-space metadata marker, without inventing a bank/computer reference.

The selected expiry caller below now supplies strict due-list traversal and
assignment removal. Saved phase storage and known-phase dispatch are described
below. Selected startup policy and explicit abandonment are implemented
separately. These private candidates do not
enable live fine admission or establish interactive parity.

## Selected fine expiry

Read-only reinspection of Agent::CheckMissionDueDates (0x08100be0) and
NotificationEvent::CheckMissionDueDates (0x0816c4c0) at the pinned identity and
revision above confirms strict Date::After, type-20 direct DidntPayFine and
same-index continuation after removal. Notification recurrence copies its own
event date before advancing 1,440 minutes. Due processing uses neither
MissionFailed nor the confirmation receipt predicate.

Selected missions.fine-expiry now owns the due predicate, traversal and pure
initial/recurring deadline query. C++ supplies the bounded mutable assignment
view, composes the existing selected missions.fine-failure child, then removes
the fine in the same private world. This shares the implemented legal-request
owner rather than duplicating DidntPayFine. Custom due selection and custom
legal policy are independent extension points. No default predicate is reapplied
after replacement.

The [API contract](../content/fines-and-investigations.md#selected-fine-expiry) defines the new
modding boundary. [Checks](../../tests/fine_expiry.py) compare adjacent and mixed
assignments, equality/future dates, final IDs, signed amounts, receipt irrelevance,
no generic mail/rating/reward effects, queue/sequence/date failure rollback,
independent replacements, nested failure categories, cancellation, logging equality
and saved continuation. Known saved daily phases now compose these candidates
through the dispatcher below. Selected startup policy and explicit abandonment
are implemented separately. Automated candidates do not establish native execution or interactive parity.

## Explicit fine abandonment

Read-only reinspection on 2026-11-19 of MissionGenerator::MissionFailed at 0x0812f100 and
MissionInterface::AbandonClick at 0x0807c890 uses the pinned binary and revision
above. The first click changes Abandon to ! ABANDON !. The second validates the
pane's pointer against the current assignment at its captured index, invokes
MissionFailed with Player, destroys/removes that mission and returns to no local
screen. The [mission view](../content/runtime.md#mission-details) selects confirmation.

MissionFailed validates both arguments, then changes the world's Player score by
signed difficulty times -2, even when its person argument is another actor. Its
type-20 branch calls DidntPayFine for that actor, then sends a message to PLAYER
from the mission's raw employer. It ignores the generic failure reason and
mission description. The subject is Failure to pay fine. The body is exactly:

```text
You have chosen not to pay a fine. As such, legal proceedings will begin against you shortly.

You are advised to seek legal assistance.
```

There is no trailing newline. Default difficulty zero skips only the score
change, not legal requests or mail. The distinct Agent::CheckMissionDueDates
path above directly invokes DidntPayFine and removes the fine without this
rating/mail prefix.

The default world.mail abandon branch now maps that behavior to shared Lua
ratings/notices, the independently selected missions.fine-failure child, then
mail.fine.failed.subject/body and failed-assignment removal. Existing
mail.failed.from supplies employer formatting. All IDs are qualified under
org.hackerelite.base. No fine-specific UI behavior or storage field is added.
SessionMail owns invocation-local captured-amount composition and validates the
complete candidate; commitMailSend publishes the queue with ratings, messages
and removal under its existing complete-world guard. The new world-mail-v11
host and custom-policy meaning are defined in the
[canonical contract](../content/mission-contact.md#explicit-fine-abandonment).

[Checks](../../tests/fine_abandonment.py) compare score guards/floors/notices,
zero difficulty, signed fine extremes, exact subject/body/raw sender, native
178/180-minute captured-gateway requests, unchanged payment/evidence/RNG and
checked publication/save/reload. Independent parent/child omission and timing
replacements, legacy feature rejection, invocation/index bounds, duplicate
requests, capacity/identity exhaustion, cancellation, stale queue authority and
late parent/child errors exercise rollback without default fallback. These use
synthetic assigned fines. The [earned abandonment journey](#earned-fine-abandonment)
adds the active-catch and UI path. Additional-account acceptance, physical input,
audible output and native executable parity remain unverified.

## Ownership and remaining implementation

Lua owns amount/deadline calculations, destination selection/order, receipt
predicates and fallback, daily scheduling, failure policy, legal request dates
and reason selection. English catalogs own all displayed descriptions,
instructions, offences and replies. C++ owns typed captured references and fine
facts, stable assignment IDs, validated bank/log observations, ordered list/queue
mechanisms, checked complete-world publication and storage. Existing C++ mission,
mail and Finance controllers retain navigation and presentation ownership.

Typed fine storage and private caught assignment composition are implemented as
described above. Saved daily phases now compose expiry beside queued confirmation.
Selected startup policy is implemented below. Complete active/saved caught
publication composes disconnect/response/legal effects with RNG, assignments,
mail and queue changes atomically. The live primary-account bank-transfer path
now has earned default/custom payment and confirmation UI checks below. Active
expiry/failure selection after reload is checked below. These synthetic journeys
do not establish full native parity.
The linked mission and mail contracts define the public APIs. Native evidence
establishes default behavior, not the meaning of the new modding interfaces.

## Earned primary-account payment

Read-only reinspection of IsMissionComplete_PayFine 0x081300f0 and
Person::ChangeBalance 0x08164610 retains the pinned Linux reference/revision
above. Confirmation reads original incoming receipts and has no ordinary reward;
current-account changes remain distinct from total linked money. No production
rule, controller, public API, runtime contract or save schema changes in this
acceptance check.

[fine-payment-journey-contract](../../tests/fine_journey.py) exercises default and
custom policy through Desktop. A native-generated ordinary computer with action
5 supplies the fine/disconnect trigger. Real Password Breaker work begins tracing;
the fixture advances each active deadline until the existing caught publisher
assigns the fine and retires access. The default amount and midnight seven-day
due date are checked; a public caught-response replacement changes the fine to
777. The mission UI displays the generated terms. An unpaid Reply/Send retains
the assignment and money.

The Player logs into the current customer account and uses the real transfer
form to pay the captured destination and exact amount. The result page, source
debit and destination credit agree. Transfer leaves the fine assigned. The
checkpoint retains the actual receipt and fine before confirmation. A fresh
process opens that complete state unchanged and sends the confirmation through
the existing mail UI. Both paths remove the assignment and present Fine paid,
with no additional balance, Uplink or Neuromancer reward. Finance displays the
actual post-payment balance.

Uninterrupted and restored runs agree after confirmation and two daily due-check
boundaries, including bank logs, RNG, assignments, messages and schedule order.
Read-only continuation preserves profile bytes and modification times. Both
providers passed locally. The fixture supplies payment funds and installed
software, suppresses unrelated offers and postpones other recurring events.
It uses generated SDL input and synthetic assets. Earned expiry has its separate
check below, followed by earned abandonment. Additional-account payment has its
separate check below. Active expiry/failure evaluation after reload, physical input,
audible output and native executable/pixel parity remain unverified.

## Earned additional-account payment

[fine-additional-payment-journey-contract](../../tests/fine_journey.py) uses the
same earned catch, default amount/deadline and 777-credit caught replacement as
the primary journey. The fixture declares a funded, signed-key Player account at
a second bank, saves it and opens it normally before gameplay. It does not test
account creation.

Finance selects the additional account and starts its dial. Selection returns to
the original account while the dial is pending. The retained customer scope then
opens the transfer form and pays the captured fine destination. The result page,
additional-account debit and destination credit agree; the current account,
including its loan and history, remains unchanged. The actual transfer creates
the destination's original incoming receipt, and the fine remains assigned.

The checkpoint preserves both account owners, the receipt and assignment. A
fresh process opens them without file writes or regeneration, then sends the
confirmation through Reply/Send. Default and custom caught cases agree with their
uninterrupted runs after the Fine paid mail UI and two daily boundaries. Confirmation
changes no bank account, history or ordinary mission reward. Finance displays the
two-account total after the debit. These Player accounts share the registered
owner name; deferred raw-owner fallback retains its separate predicate checks.

The native evaluator at 0x081300f0 and original scan at 0x08107e30 were reinspected
at the pinned binary/revision above. This acceptance changes no production rule,
controller, script API, runtime contract or save schema. Fixtures supply funds,
software and known accounts; synthetic assets and generated input do not establish
physical input, audible output or native executable/raster parity.
[Expiry/failure rule selection](#fine-expiry-and-failure-rule-selection-after-reload)
has its separate earned-checkpoint checks.

## Fine payment rule selection after reload

[fine-payment-reselection-journey-contract](../../tests/fine_journey.py) adds two
fresh-process policy changes to the earned additional-account journey. A valid
`missions.fine-payment` replacement returns unpaid for a checkpoint containing an
actual payment receipt. The confirmation UI shows Outstanding fine still not paid,
retains the complete assignment and changes no bank value or history. Two daily
boundaries preserve the fine before its captured deadline. A later process uses
the default rule on the original checkpoint and reaches Fine paid; its world agrees
with the uninterrupted default continuation.

The inverse case earns an unpaid fine, selects the additional account and saves
without a transfer. A replacement returning paid completes confirmation and
shows Fine paid without changing money or creating a receipt. A later process
using the default rule retains that fine and shows the unpaid reply. Both
replacements are deliberate policy differences from the native receipt predicate.

Default/custom caught amounts are preserved in every opening alongside all saved
world facts. The selected rule owns each new decision; captured receipts and
objectives do not cache the saved provider's result. Reload continuations preserve
profile bytes and mtimes, and each UI assertion observes the new reply rather
than an earlier unpaid message. No production rule, public API, runtime contract
or save field changes. Active expiry/failure policy changes after reload are
checked in the next section. Synthetic input/assets do not establish physical
input, audio or native executable/raster parity.

## Fine expiry and failure rule selection after reload

[fine-expiry-reselection-journey-contract](../../tests/fine_failure_journey.py)
and fine-abandonment-reselection-journey-contract reload earned unpaid checkpoints
under public expiry/failure replacements. Both start with actual active-catch
fines, unpaid confirmation and selected additional accounts. The captured amount,
objective, account histories and known daily phase agree with the saved world on
opening. Profile bytes and mtimes stay unchanged. Default and custom caught
amounts are checked separately.

The selected expiry initializer fails if invoked. Known-phase opening therefore
must retain its saved cursor. Active checks use a six-hour successor and allow
expiry during the day before the captured deadline. Intervening checks retain
the full assignment. This changes eligibility as well as cadence without rewriting the
deadline. The failure replacement schedules warning/seizure at 181/183 minutes
from failure, using the earned amount and captured gateway. Confirmed abandonment
uses the same newly selected failure rule before the due date, including the
native two-release UI and employer failure mail.

Pending and warned process restarts preserve complete accepted request values.
A further pending restart selects failing expiry and failure modules; the saved
warning and seizure still run without consulting their producers. Uninterrupted,
pending, warned and changed-producer worlds agree through Disavowed and the frozen
report, with tracing both off and on. Finance and the report retain both accounts'
combined money. No payment, receipt, reward, rating or RNG change accompanies
failure. Each journey protects the original earned checkpoint's bytes and mtimes.

Read-only Ghidra reinspection of Agent::CheckMissionDueDates 0x08100be0 and
ConsequenceGenerator::DidntPayFine 0x08122b80 used the reference identity and
revision recorded above. Native expiry requires a strictly overdue type-20 fine;
failure captures its amount/gateway with warning/seizure at 178/180 minutes.
Earlier eligibility, six-hour checks and 181/183-minute requests are deliberate
custom-provider differences. The checks establish selected-rule and saved-state
behavior in Hacker Elite with synthetic assets and generated input. They do not
prove physical input or native executable parity.

## Earned unpaid-fine expiry

Read-only reinspection on 2026-11-19 retained the pinned reference and revision
above. Agent::CheckMissionDueDates `0x08100be0` calls DidntPayFine for an overdue
type-20 assignment, then removes it. It does not call ordinary MissionFailed.
NotificationEvent::CheckMissionDueDates `0x0816c4c0` advances its previous date by
1,440 minutes. DidntPayFine `0x08122b80` captures the Player gateway and fine
amount, scheduling the warning 178 minutes after processing and seizure two
minutes after that. The [seizure contract](gateway-seizure.md#native-seizure-event)
owns warning proximity and equal-ID disavowal.

[fine-expiry-journey-contract](../../tests/fine_failure_journey.py) uses the existing
payment journey's unpaid checkpoint mode. Password Breaker and active tracing
earn the fine from an ordinary action-5 host; an unpaid confirmation retains it.
Frontend then presents its terms, advances daily checks through HUD
speed controls, removes the expired HUD entry and preserves money, receipt
history, messages, ratings and RNG. Default cadence is daily; a selected custom
expiry rule uses 12 hours, alongside the existing custom caught amount of 777.
The fast clock retains its separate one-second queue-head adjustment.

Separate processes resume accepted pending and warned checkpoints. Their saved
payloads, warning proximity, consumed requests and terminal worlds agree with
the uninterrupted expiry continuation, with tracing disabled and enabled. Only
the storage generation differs between independent checkpoint slots and is
excluded from gameplay comparisons. Opening and report viewing separately retain
exact profile bytes and modification times. A further pending reload selects an
expiry provider that fails on activation: known phase and owned legal requests
continue without invoking or regenerating expiry.

The committed removal emits one tracing expiry summary and mission ID; restored
requests emit neither again. Warning increments proximity by two, then the live
terminal handoff saves before entering Disavowed. Return opens Login, and loading
again presents the frozen report with the earned fine amount in its reason.
These synthetic input/assets checks change no production rule, controller, VM or
save schema. Additional-account failure has its separate check below.
[Expiry/failure rule selection](#fine-expiry-and-failure-rule-selection-after-reload)
is checked separately. Physical input, audible output and native executable/raster
parity remain unverified.

## Earned fine abandonment

[fine-abandonment-journey-contract](../../tests/fine_failure_journey.py) starts from
the same earned unpaid-fine checkpoint, then confirms Abandon before the fine's
deadline. The first release changes only the caption. Closing/reopening the pane
resets that transient confirmation; two subsequent releases publish removal,
failure mail and legal requests together and retire the pane. With the native
zero difficulty, money, original evidence, Uplink/Neuromancer scores and ratings,
credit and RNG remain unchanged. The mail UI reveals the employer's fine-specific
subject/body, without the ordinary mission description or failure reason.

Default warning/seizure requests retain the 178/180-minute offsets. The custom
child shifts them to 179/181 minutes; the existing caught replacement supplies
777 as the fine amount. Pending/warned process restarts preserve the captured
amount, gateway, reason and consumed-event order through Disavowed and the frozen
report. Reloading pending requests under failing expiry and fine-failure
providers does not regenerate them or activate either producer.

GameSession::commitMailSend now reports actual committed fine removal and added
message/request counts at tracing v1, with the selected mail/failure providers.
The configured failure selection is distinct from whether a custom parent
invoked that child. First-release confirmation, failed/stale/cancelled commands
and resumed legal requests emit no successful abandonment record. The private
contract checks those discarded cases; the earned journey compares tracing
disabled/enabled worlds and checks one record only on the committing run.
Profile bytes/mtimes remain unchanged during opening and frozen-report viewing.
The shared driver retains expiry as a separate scenario. No game rule, public
script interface or saved field changes. Additional-account failure is checked
below. Active expiry/failure evaluation after reload, physical input, audio and native
executable/raster parity remain separate.

## Earned additional-account failure

[fine-additional-expiry-journey-contract](../../tests/fine_failure_journey.py) and
[fine-additional-abandonment-journey-contract](../../tests/fine_failure_journey.py)
extend the earned failure paths above to a saved two-bank Player list. The fixture
supplies unequal balances and selects the second account through Finance after
an actual active-catch fine and unpaid confirmation. Opening retains that
selection, the original starting-bank role, both account histories and the fine.
Finance displays the combined 37,000 credits before failure.

Default/custom expiry and abandonment retain their existing timing, confirmation,
mail and committed diagnostic checks. Failure leaves every account value, history,
rating and RNG unchanged. Independent processes resume pending and warned
checkpoints, including pending requests under changed producers, with tracing
off and on. They agree with uninterrupted continuation through warning,
Disavowed and the frozen report. The terminal report
captures the two-account total, independently of the selected account's 17,000
credits. Opening and frozen-report viewing retain profile bytes and mtimes.

Agent::CheckMissionDueDates 0x08100be0 and ConsequenceGenerator::DidntPayFine
0x08122b80 were reinspected at the pinned binary/revision above. The due and legal
contracts depend on the fine and gateway, independently of current-account
selection. This adds acceptance coverage without a new game rule, script API,
controller or saved field. Known accounts and funds remain fixture inputs.
Changed pending producers are not activated; active expiry/failure evaluation
after reload remains open. Generated input and synthetic assets do not prove
physical input, audio or native executable/raster parity.

## Saved daily phase

Read-only reinspection of ScheduleStartingEvents `0x0816b5a0` and
CheckMissionDueDates `0x0816c4c0` retained revision `1792877132011:770c9b27:4`.
Startup schedules notification type 4 at the current date, after security breach
type 3 and before later NPC/type-8 expiry/type-9 interest entries. The callback
checks Player assignments first, copies its own event date, advances it by 1440
minutes and schedules the next type-4 notification. The cursor therefore belongs
to the event, even when processing is late. Existing strict due-prefix/two-pass
scheduler behavior applies. [Mail update evidence](mission-mail.md) establishes
that person/mail updates precede scheduled events.

Standalone body 48 maps this phase to WorldSchedule's optional missionDueEnabled
and payload-free MissionDueCheck event. The optional flag distinguishes unknown
older history from explicitly disabled policy. An enabled complete world
requires at least one event, and both other phase states require an empty
daily-check set. Each event owns its deadline, including when two share a date.
The selected fine-expiry rule retains gameplay cadence and due-list policy.
Storage and inspection read the saved phase and deadlines directly.
Opening preserves known enabled phases without activating expiry. The shared
dispatcher executes those events as described below.

Codec checks cover known/unknown/disabled histories, raw past/current/future/max
cursors, queue sequences, complete-world guards, invalid cardinalities and strict
payload/version/boolean shapes. Independent wire inspection retains raw values
without rewriting source files. Two-slot resaving/opening checks preserve history
and preserve known enabled live entry. Startup selection, recurring UI acceptance
and native gameplay parity remain open.

## Known daily phase execution

Read-only reinspection of Agent::CheckMissionDueDates `0x08100be0`,
EventScheduler::Update `0x08169ce0` and UpdateProcessEvents `0x08169b70` at the
pinned identity/revision confirms list compaction, strict due-prefix detachment
and at most two passes. A callback's new events cannot enter its current detached
batch. Native type 4 schedules its successor only after checking assignments,
so native legal requests enter the queue before the successor. Standalone
sequence allocation follows that insertion order.

SessionSecurity now executes saved enabled MissionDueCheck events through selected
fine-expiry and fine-failure, after mail preparation and before publishing the
complete world. Queue-aware candidates own a world without an attached schedule
and a separate partial queue. They preserve the complete-state requirement for
exactly one enabled periodic event without inventing a temporary successor before
legal requests. After checking, the selected cadence receives the previous event
date and its strictly later result is inserted. A recheck of the type-4 callback
and Player scan at revision `1792877132011:0c9fe5fc:47` retained the same order
and date source for the pack registry mapping. Default overdue recurrence remains
bounded by the shared scheduler's two passes. Disabled phases remain inert;
selected opening now prepares unknown history as described below.

The [dispatch check](../../tests/fine_due_dispatch.py) uses synthetic runtime facts
to compare default/custom expiry and cadence, current processing-time requests,
strict event/mission equality, two-pass backlog, equal-date insertion, selected
paid-mail removal before expiry, late child/deadline/capacity failure rollback,
stale publication and saved continuation. Existing private expiry/failure checks
retain their complete-world APIs. Assigned Player fines now reopen, while
board/Contact and NPC fine admission remain gated. These dispatch checks do not
establish earned fine payment or recurring UI/gameplay acceptance.
The [canonical contract](../content/fines-and-investigations.md#known-daily-phase-dispatch) defines
this composition without a new Lua host, feature, save schema or runtime version.

## Selected daily initialization

The same pinned ScheduleStartingEvents (0x0816b5a0) recovery establishes the new-world
type-4 phase at the current date, after type 3 and before type 8/9. Native warm-up
does not establish the phase for a standalone restored world with unknown history.
The selected fine-expiry-v2 initializer therefore defines that mapping explicitly:
new worlds use now; restored unknown history uses now +1,440 minutes; zero is an
explicit replacement choice to disable the phase. Known enabled/disabled history
skips the query. This is modding/migration policy, distinct from native proof.

The existing body-48 flag/event and queue-aware dispatcher are reused unchanged.
Committed diagnostics capture actual removed IDs, inserted request counts and
selected providers during preparation, then report them only after publication.
No offence, receipt or message content is logged. Empty scans and failed/dropped
candidates report no successful expiry. [The contract](../content/fines-and-investigations.md#daily-phase-initialization-and-diagnostics)
and [checks](../../tests/fine_schedule.py) cover default/custom phase order,
known-state preservation under an erroring initializer, initial-date bounds and
restored overflow, typed instruction/heap/cancellation failures, malformed
providers, rollback, stale publication, logging equality and fresh-process captured
legal continuation. No complete fine admission, caught/NPC publication or native
interactive parity is established.
