# Recurring loan interest

L3a selects native loan interest for the required recurring-gameplay proof.
This record recovers the contract and maps the selected live publication path.
[The byte and arithmetic ledger](../../tests/fixtures/loan-interest.json) records constants, strings
and boundary vectors. Native strings remain Introversion Software text.

## Reference

Read-only recovery uses `/Users/alex/Uplink.gpr`, `/Linux/uplink.bin.x86`,
x86:LE:32:default/gcc, image base 0x08048000, 6,710 analyzed functions, saved
revision `1792877132011:770c9b27:4`, unsaved false. Program Information and the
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
account later with a balance and loan of 3000. The February event runs without that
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
a repeated positive account would be charged again. The standalone captures the
saved unique Player list in order. Its integrity contract rejects dangling or duplicate references rather than reproducing
native repeated charges or missing-account skips.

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
wrap the loan negative. Body 58 represents signed loans; the standalone preserves
that wrap. A wrapped nonpositive loan is skipped at the following default event.
Missing strings/location/computer can assert or crash native; the bank-name lookup
follows the loan write. Standalone validation must instead
retain the accepted state on error, including a failed notice preparation.

### Registered loan replay in macOS retail

The [pinned macOS 1.6.9 executable](session-start-date.md#recorded-macos-opening-draws)
uses binary64 for both arithmetic operations in the type-9 handler
`0x1001460e0`. Its multiply branches load 0.2, 0.4 or 0.7. At
`0x1001463e0` it divides by binary64 12.0, then truncates with
`cvttsd2si` and adds the result to the signed 32-bit loan. Ghidra revision
`1792877132011:0c9fe5fc:3` confirms that the Linux x86 handler at
`0x0816c590` retains the x87 intermediate through division.

A windowed replay loaded a private copy of the seed-123456 first save for
each of the 15 principal values in the [Linux ledger](../../tests/fixtures/loan-interest.json).
It changed the registered account's principal, moved the original queue
90 native days ahead and scheduled an isolated type-9 event at 17 March
2010 09:00:00. The scheduler at `0x1001427f0` left the event pending at
equality and charged it at 09:00:01. A notice recorded the charge, new
principal and dispatch time. The next event was 17 April 09:00:00. The
replay saved and reopened between dispatches and after the second one.

First-charge amounts agreed with the Linux vectors for 13 of 15 cases.

| Starting loan | Linux x86 charge | macOS 1.6.9 charge | macOS loan after first and second checks |
| ---: | ---: | ---: | --- |
| 7,080 | 412 | 413 | 7,493 then 7,930 |
| 7,200 | 419 | 420 | 7,620 then 8,064 |

A positive loan of one credit still produced a notice with a zero charge.
Both overflow cases saved a negative loan. The second check skipped those
loans and still advanced the queue to 17 May 09:00:00. Cash and the RNG
cursor stayed constant at each dispatch. Standalone uses the Linux x86
arithmetic on every host platform.

### Paired interest callbacks in macOS retail

In Ghidra, Linux `0x0816c590` (revision `1792877132011:0c9fe5fc:3`) and
macOS `0x1001460e0` (revision `1792887617858:aebc3458:3`) insert a
fresh type-9 callback dated one native month after the current event's
stored date.

A windowed macOS 1.6.9 replay began with a 3,000-credit loan. It moved the
original queue 90 native days ahead and placed two type-9 callbacks at 17 March
2010 09:00:00, first with equal deadlines and then with the second one a second
later. The first callback stayed pending at equality. The two charges were 50
and 101 credits, recorded in that order at dispatch, and left loan principals of
3,050 and 3,151 credits. In the staggered case, the untouched second check stayed
pending across a save and reopen after the first charge. Two April 17 successors
survived a save and reopen with the original gap. Cash and RNG stayed constant.
[The standalone session check](../../tests/session_interest.cpp) covers both
gaps, strict due time, saved order, separate insertion identities and the
remaining deadline after the first charge.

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

<a id="l3b3a-canonical-computer-data"></a>

## Canonical computer data

The bank notice reads raw Computer+0x14 after resolving the account bank through
World::GetVLocation/VLocation::GetComputer. The same raw name enters BANK and
Message::SetFrom; it is not derived from a translated caption.

| Native owner | Address | Contract |
| --- | --- | --- |
| WorldGenerator::GenerateCompanyUplink | 0x081622c0 | GeneratePublicBankServer receives Uplink. |
| WorldGenerator::GeneratePublicBankServer | 0x08157500 | GenerateInternationalBankName(company), then Computer::SetName. |
| NameGenerator::GenerateInternationalBankName | 0x0813f7e0 | snprintf of %s International Bank into 128 bytes, with failure on overflow. |
| Computer::SetName | 0x0810b400 | Assert input length below 64, copy into Computer+0x14 and terminate at +0x53. |
| WorldGenerator::GenerateUplinkInternalServicesSystem | 0x0815f5e0 | Create the fixed-address computer named Uplink Internal Services System. |
| NotificationEvent::AddInterestOnLoans | 0x0816c590 | Read the resolved computer name for BANK and raw From. |

The format at 0x081b89f4 matches 21 original ELF bytes excluding its terminator;
the text SHA-256 excluding NUL is
1435fa82edb02a66505e6d21efb76bd2e416f3dcaa6a1228fd8d65c2b88882d9.
The executable hash matches Program Information. Catalog provenance for the
interest text remains in [content origins](content-origins.json).

## Standalone mapping

`org.hackerelite.base:bank.loan-interest` owns account iteration, eligibility,
selected APR use, extended arithmetic, notice keys and the successor in Lua.
C++ BankLoanInterest captures immutable ordered account facts and composes a
validated private world; SessionSecurity dispatches it after recipient mail and
publishes through the existing Desktop preflight. Runtime v263 requires
bank-loan-interest-v3; base stays 0.1.0. The [banking contract](../content/banking.md)
is the canonical API description.

Current and additional Player loans use their actual saved owners; no NPC loan,
cash, histories, credentials, cursor, list order or RNG changes. Standalone
preserves native wrapping with unsigned 32-bit addition and signed bit reinterpretation. One successor is
chosen per event, including no-charge events. Saved computer names supply raw
senders; changing the initializer cannot rewrite a captured bank identity.
Bank display recipes and `loan-interest.subject`/`.body` stay catalog-owned.

Financial validation requires resolvable unique known Player references. The
older unknown-list path retains its existing single current account and does not
invent additional links. The standalone seeds a missing event at the next native
monthly 24th at or after now, with no guessed past charges; known dates are
preserved. The shared queue/gate/two-pass mechanism is unchanged. Known extra
accounts now open live; Finance selection and retained-page checks compose the published interest effects without changing ownership.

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

Fresh read-only recovery at revision 4 rechecks the Player list loop, signed
eligibility, per-account mail order and one successor outside the loop in
NotificationEvent::AddInterestOnLoans. No native game execution or database
mutation occurs. The existing independent arithmetic ledger remains unchanged.

The selected candidate check covers all fifteen ledger vectors including wrapped
results, maximum list budgets, custom reverse order, multi-bank effects/NPC
isolation, default/capped continuation through three codec/fresh-rule boundaries
and rejection without partial mutation. Session and recurring checks cover the
shared dispatcher and existing single-account saved UI path. See the canonical
[banking checks](../content/banking.md#l3b3b-live-loan-interest).
The runtime replay above covers the staged macOS schedule and save state.
Native UI and audio are outside that replay. The
[Finance check](../../tests/finance.cpp) separately covers live opening,
selection and charged loans in a retained bank page.
[Earned additional-account fine payment](fines.md#earned-additional-account-payment)
has a separate proof; it is outside this interest check.
