# Recurring loan interest

L3a selects native loan interest for the required recurring-gameplay proof.
This record recovers the contract and maps the selected live publication path.
[The byte and arithmetic ledger](../../tests/fixtures/loan-interest.json) records constants, strings
and boundary vectors. Native strings remain Introversion Software text.

## Reference

Read-only recovery uses `/Users/alex/Uplink.gpr`, `/Linux/uplink.bin.x86`,
x86:LE:32:default/gcc, image base 0x08048000, 6,710 analyzed functions, saved
revision `1792877132011:770c9b27:3`, unsaved false. Program Information and the
original ELF independently agree on SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Manager status reports Ghidra 12.2/MCP 7.0.0; PID 9614 serves Uplink. Doctor's
only error is the known basename versus exact-program-path mismatch. Exact-path
MCP reads succeed. No project mutation or native game execution occurs.

| Native owner | Address | Contract |
| --- | --- | --- |
| NotificationEvent::ScheduleStartingEvents | 0x0816b5a0 | Queue type 9 at current world date. |
| NotificationEvent::Run | 0x0816d1f0 | Dispatch type 9 to AddInterestOnLoans. |
| NotificationEvent::AddInterestOnLoans | 0x0816c590 | Charge known positive-loan accounts, deliver notices, enqueue successor. |
| EventScheduler::ScheduleEvent | 0x08169de0 | Sort by date, preserving insertion order among equal dates. |
| EventScheduler::UpdateProcessEvents / Update | 0x08169b70 / 0x08169ce0 | Detach due prefix, run it, optionally repeat once. |
| World::Update | 0x081702f0 | Update world objects before scheduler, then plot; strict two-second gate. |
| BankAccount::GetAccount | 0x08108230 | Resolve address and account number; missing/non-bank account returns null. |

## Schedule and startup

World::World at 0x08171c30 starts at 00:00:00, 24 February 2010.
Game::NewGame at 0x0805b6f0 schedules events before GenerateAll and world warm-up.
The initial same-date notifications are types 1, 2, 3, 4, 6, 8, 9 in that order.
The type-9 handler always schedules another type 9 at its own previous run date
plus 43,200 minutes, including when no account was charged. Uplink uses thirty-day
months: this is one native month, with a midnight-on-the-24th phase. It is not
Gregorian date arithmetic or thirty days from the processing/login time.

GenerateAll at 0x08162650 calls GeneratePlayer at 0x08155e70 before warm-up.
That player has no bank account. Registration Script33 at 0x08060ea0 creates the
3000-cash/3000-loan account later. The February event therefore runs without that
account. A March event can also be consumed before registration; an unconditional
first paid date cannot be inferred from the account's creation or current date.
The actual pending event is the authority. This recovery does not establish the
interactive registration/frame interleaving or a native saved-game import.

World::Update admits work only when now is strictly after its next-update date.
It updates world objects, including computers and people/mail, before events,
then sets the next world gate to now plus two seconds. Scheduler admission is
also strict: an event dated exactly now stays pending. Each pass detaches the
whole due prefix before running callbacks, preserving its order. A new pass runs
only if callbacks changed the remaining queue count, with at most two passes
per world update. Interest enqueues one successor, so a late schedule can charge
twice in that update, then wait for the next world gate. Do not replace this
with an unbounded catch-up loop. Each charge reads the newly compounded loan.

## Account effects and arithmetic

The handler scans Player's known account strings at Person+0xec in list order,
parsing address and number with the internal `%s %s` format. Missing accounts and
signed loans at or below zero are skipped. Duplicate references are not removed;
a repeated positive account would be charged again. The standalone currently
models one canonical account, so general multi-account behavior remains outside
the selected implementation scope.

For each positive loan, choose the annual rate from the original principal:

| Loan | Annual rate |
| --- | --- |
| 1..3000 | binary64 0.2 |
| 3001..7000 | binary64 0.4 |
| 7001..10000 | binary64 0.7 |
| Above 10000 | 100%, no multiply |

The signed integer enters x87 binary80, is multiplied by the binary64 constant
where applicable, then divided by binary32 12.0. There is no binary64 product
store. FDIV at 0x0816c5d0 is followed by truncating FISTP at 0x0816c5f2; the prior
control word is restored. The resulting integer is added to the loan and stored
at 0x0816c607. For example, 3000 becomes 3050, then 3151 on the next charge.
7200 incurs 419; prematurely storing the product as binary64 would yield 420.
The ledger includes thresholds, zero-interest positive loans and overflow cases.

Cash at BankAccount+0xcc and bank logs are unchanged. Even a positive loan whose
interest truncates to zero produces a notice. No RNG is consumed in the handler
or its examined successful delivery path. Native signed-32-bit addition can
wrap the loan negative. Standalone nonnegative loan storage cannot represent
that result: implementation must reject it before publication and document the
unsupported range. Missing strings/location/computer can assert or crash native;
the bank-name lookup follows the loan write. Standalone validation must instead
retain the accepted state on error, including a failed notice preparation.

## Notice and persistence

The subject is `Interest charged`; From is the bank computer's name, To is the
protocol value `PLAYER`. The body lists IP, BANK, ACCNO, charged amount and new
loan. The ledger preserves all fragments and whitespace, including no separator
between `loan.` and `Your new loan is`. Message::Send at 0x08163620 stamps the
processing world date and immediately gives the message to the player through
Player::GiveMessage at 0x081661d0, Agent::GiveMessage at 0x081019e0 and
Person::GiveMessage at 0x081645f0. This is an inbox append, not outgoing NPC mail
or mission evaluation. Multiple catch-up notices share the processing date.

| Persisted native state | Save / Load |
| --- | --- |
| Account balance and loan | BankAccount, 0x08107af0 / 0x08107bf0 |
| Known account references | Person::Save, 0x08163d60, includes list at +0xec |
| Ordered pending event list | EventScheduler, 0x08169d40 / 0x08169d90 |
| Notification type and base event date | NotificationEvent, 0x0816b1c0 / 0x0816b220; UplinkEvent, 0x0816eeb0 / 0x0816ef00 |
| Calendar fields and enabled flag | Date, 0x08121740 / 0x08121850 |
| World date and scheduler | World, 0x08170470 / 0x08170530 |

LoadLList at 0x08057aa0 reconstructs events in saved order. Dates omit the host
last-tick measurement. World omits its transient next-update date; standalone
already persists worldNextUpdate deliberately for deterministic restart. Keep
that existing contract. Canonical loan, inbox and pending deadline are the
required durable state. This use case does not require a Lua heap or provider
counter, and does not justify pretending unsupported provider schemas work.

## Standalone boundary and next slices

Lua should own charge eligibility, arithmetic and monthly successor selection
under proposed `org.hackerelite.base:bank.loan-interest`. Reuse the selected
`bank.loan-terms` authority for annual rates rather than duplicating its tier
table. Reuse finite extended arithmetic operations without introducing a double
store. C++ owns account references, checked candidates, calendar/numeric
mechanisms, persistence and inbox/UI preparation. The existing shared world
dispatcher must run this after people/mail, before advancing its gate.

Proposed catalogs are `org.hackerelite.base:loan-interest.subject` and `.body`,
with named address, bank, account, interest and loan arguments. Keep raw sender
data separate from localized bank display text. Existing BankAccountPage and
MailReader should display results without new UX policy. This is a planned API;
no provider, host, feature, schema or catalog is added by L3a.

L3b must define new-session seeding and one-time upgrades for older standalone
bodies explicitly: their simplified warm-up has no saved scheduler to recover.
Do not guess retroactive charges or reset deadlines on restore. New-format saves
must require valid schedule state. Stage loan, inbox and deadline together with
the existing world candidate and C++ presentation preflight. L3c must prove
multiple default/custom boundaries, unchanged UI, uninterrupted versus restarted
state/RNG/order and rejection/rollback without default fallback.

## Checks and limits

Fresh Ghidra calls cover the functions above and their reachable creation,
delivery and save paths. ELF PT_LOAD bytes independently match all eleven
terminated string fragments and four numeric constants in the JSON ledger.
An Intel macOS C++20 scratch harness replays equivalent x87 arithmetic with a
64-bit-significand control word and truncating integer conversion. All fifteen
ledger vectors agree with existing portable ExtendedFloat operations and an
independent Fraction reference rounding each arithmetic step to 64 significant
bits. The harness links the existing Dev math/SoftFloat libraries; it does not
execute Uplink or a newly implemented interest rule.

The original source HEAD/status and 153 guarded files, plus sixteen retail
archives, are unchanged. No code is imported. There is no engine build/install
change or new production test in this recovery slice. Native runtime/UI/audio,
interactive startup timing, other executable variants and platform execution
remain unverified. L3b/L3c and all unrelated acceptance gates remain open.

## L3b1 selected candidate rule

[BankLoanInterest](../../src/game/bank_loan_interest.h) now activates
org.hackerelite.base:bank.loan-interest with the supplied selection's existing
BankLoanTerms owner. Lua owns positive-loan eligibility, selected rate use,
extended calculation, notice keys and the monthly successor. C++ validates
captured input, nonnegative signed-32-bit charge/loan, forward uint32 deadline
and producer-authorized text, returning an owned candidate without modifying
the session. The shared dispatcher will own due admission; no processing-time
input or second timer is introduced here.

Base 0.122.0/runtime v121 add bank-loan-interest-v1, evaluate(integer, integer)
returning nil, annual_rate/schedule/charge and the ten existing extended numeric
operations. No numeric patch, provider schema or body-8 field changes. Both
candidate text entries are now catalogs with
[provenance](content-origins.json).
The bank name remains an owned leaf reference resolved in the display locale;
canonical address/account and raw sender facts remain separate.

The focused contract consumes all fifteen recovered arithmetic vectors,
including rejecting native wrapped loans. It checks default compounding and
exact notice whitespace, zero/zero-truncated charges, calendar/range/input
failures, selected 17% terms, the public five-credit cap, explicit waivers,
catalog-only/pseudo/fallback text, stale numeric handles, provider errors,
budget, cancellation and latched no-fallback lifetime. The temporary experiment
above remains independent native-arithmetic evidence rather than a Lua test.
Exact build/install/check results are in [historical slice log](../STATUS.md#historical-checks).

This owner is not yet activated by session opening or dispatched by the
application. L3b2/L3b3 must persist the pending schedule and atomically publish
world/inbox/UI candidates before any live charge is enabled. Multiple-boundary
save/restart/UI proof remains L3c, along with the native interactive startup
uncertainty and other acceptance limits recorded above.

## L3b2 canonical schedule

Body 9 now requires loan_interest_next as a nonzero uint32 native-calendar date.
The codec accepts overdue/custom phases and preserves them exactly. Bodies 1..8
retain an unknown optional value on decode; neither decoding nor storage selection
executes Lua or writes files. Encoding requires selected preparation first.

Host-free initialize(now) joins evaluate under bank-loan-interest-v2. Selected
preparation calls it only for missing state, checks a nonzero representable date
at or after now, and returns a copied candidate. Known deadlines skip activation,
including overdue dates. The default chooses midnight on the next native monthly
24th at or after current time. Exactly midnight stays pending; one second later
selects the following month. This preserves the recovered phase while explicitly
choosing no guessed retroactive charges for the simplified standalone warm-up and
older records without an event cursor. It does not prove native interactive
registration's first paid date. The public capped-charge pack uses the same seed.

createSession prepares this after chosen start time. SessionOpening upgrades
older missing state privately, retaining original selected bytes for its stale
publication check. A restored opening never writes its upgrade; a later ordinary
save emits body 9. The explicit --save-current probe also prepares missing state;
--load remains read-only. Failed seeding/cancellation leaves input and files intact.
There is no generic event queue, provider counter or native save import.

Base 0.123.0/runtime v122 version the new export and retire v1. Eighteen providers
and extended numeric patches stay fixed. Native-phase boundary tests include
before/at/after midnight, February 30, year carry and end-of-range rejection.
Codec checks reject missing/null/zero/mistyped/out-of-range current values and
preserve overdue/max/custom values. Selected/error/host/budget/cancellation and
read-only older-opening checks distinguish initialization from inspection.
See [historical slice log](../STATUS.md#historical-checks) for exact build/install results. Live charging
and multiple-boundary default/custom restart/UI acceptance remain L3b3/L3c.

## L3b3a canonical computer data

Fresh exact-program reads at the reference identity/revision above confirm the
bank notice's raw sender comes from Computer+0x14. AddInterestOnLoans resolves the
account bank through World::GetVLocation/VLocation::GetComputer, inserts that name
into the body and passes it directly to Message::SetFrom. It does not derive the
sender from a localized UI label.

| Native owner | Address | Contract |
| --- | --- | --- |
| WorldGenerator::GenerateCompanyUplink | 0x081622c0 | GeneratePublicBankServer receives Uplink. |
| WorldGenerator::GeneratePublicBankServer | 0x08157500 | GenerateInternationalBankName(company), then Computer::SetName. |
| NameGenerator::GenerateInternationalBankName | 0x0813f7e0 | snprintf of %s International Bank into 128 bytes, with failure on overflow. |
| Computer::SetName | 0x0810b400 | Assert input length below 64, copy into Computer+0x14 and terminate at +0x53. |
| WorldGenerator::GenerateUplinkInternalServicesSystem | 0x0815f5e0 | Create the fixed-address computer with name Uplink Internal Services System. |
| NotificationEvent::AddInterestOnLoans | 0x0816c590 | Read the resolved computer's name for BANK and raw From. |

The format at 0x081b89f4 matches 21 original ELF bytes excluding its terminator;
the text SHA-256 excluding NUL is
1435fa82edb02a66505e6d21efb76bd2e416f3dcaa6a1228fd8d65c2b88882d9.
The complete executable hash matches Program Information. Manager reports the
same ready PID and known doctor basename mismatch; exact-path metadata/functions
succeed. No project mutation or native execution occurs.

The standalone initializer now exposes computer_name(key), with explicit Lua data
for the bank and Internal Services. This is a new host-free data contract based
on those recovered uses, not an assertion that the native game has a scripting
extension. Its qualified static-name selector belongs to session.initialize;
ContentSet authorizes the catalog reference without using its displayed value.
C++ queryComputerName validates at most 63 UTF-8 bytes without NUL. Empty is
unknown; other producers/dynamic recipes reject. This query adds no world, RNG,
clock, mail or storage operation and does not widen message_sender ownership.

Base 0.124.0/runtime v123 version session-initialize-v5 with five exports and
retire v4. Eighteen providers, body 9 and numeric patches remain. Tests separate
default native data from custom names, translated/pseudo labels, byte boundaries,
reference authority, module/query failures, host access, budgets and cancellation.
The existing raw message sender field will capture the fact when L3b3b implements
atomic interest publication. No live charge or recurring acceptance is claimed.

## L3b3b shared-world publication

Fresh exact-program World::Update, EventScheduler::Update and
UpdateProcessEvents reads at the reference identity/revision above recheck object
updates before events, strict Date::After admission and the two-pass bound.
Existing account/arithmetic/message findings remain the policy authority. No
native execution or Ghidra mutation occurs.

SessionSecurity now retains the selected BankLoanTerms and BankLoanInterest
instances together, with terms declared before its borrower. GameSession's bank
account query uses that same terms instance. A retained world command owns their
lifetime; reset/replacement cancels both. This replaces the separate terms
transfer through SessionOpening, without adding a second selected rule.

The existing admitted computer/recipient candidate now dispatches strictly due
interest after mail. C++ implements the recovered event-admission/two-pass
mechanism; Lua selects eligibility, charge, text and successor. Each pass sees
the new candidate principal. C++ appends current-date PLAYER inbox metadata with
the bank's display reference and separately queried raw computer name. Capacity,
identity, name or later-pass failures discard the complete world, including
preceding security/mail effects. Computer-only updates cannot bypass due events.

Commit checks captured state and active owner/rules, then transfers loan, inbox,
mail identity and deadline with the existing world fields. C++ Desktop's existing
notification/pane/cue/disconnect preflight still controls publication. Interest
adds no mission completion/success cue and performs no storage write. Cached
account values retain their existing poll timing. Native success cases do not
need a new Lua host, catalog, schema or body version; base 0.124.0/runtime v123,
eighteen providers, body 9 and the gameplay digest remain unchanged.

Focused checks cover equal/shared boundaries, compounding/two-pass limits,
zero-loan/zero-truncation results, selected cap/rates/cadence, mail order,
combined caught/mail/interest success and later rollback, raw-name/capacity/range
failures, consumed/stale/cancelled commands, shared terms retirement and reset
with a held command. Desktop checks cover accepted notices, the existing reader,
mail-only audio, notification collision retry and missing-glyph rejection.
These are synthetic contract checks. L3c must still establish recurring
uninterrupted/restart equivalence and existing-view consequences across multiple
default/custom boundaries; native runtime/physical/listening/platform gates stay
open. Exact checks and limitations are recorded in [historical slice log](../STATUS.md#historical-checks).
