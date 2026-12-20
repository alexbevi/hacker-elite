# Bank loans and interest

[All content contracts](../CONTENT_PACKS.md). Read only the affected domain.

## L3b1 loan-interest candidates

Target `org.hackerelite.base:bank.loan-interest` requires behaviors-v1 and
bank-loan-interest-v3, null state_schema, exactly
`initialize(now: integer) -> integer` and `evaluate(deadline: integer) -> nil`.
BankLoanInterest activates the selected provider through ContentSet::activate;
its borrowed ContentSet and selected BankLoanTerms must outlive it. One evaluate
call handles one admitted event, including an empty captured account list.
Runtime v263 records the changed VM contract. Base remains 0.1.0; v2 providers
reject rather than receiving a compatibility adapter. No saved field or schema changes.

C++ captures up to 256 distinct Player account references in saved list order.
Each has a signed-int32 loan and account number, a nonempty UTF-8 address of at
most 23 bytes and an authorized leaf bank-name recipe. Capture validation precedes
execution and does not retire a healthy provider. Host indices are zero-based;
all reads observe this immutable invocation snapshot, including after a charge.
Returned charges own their account index and text recipes, in request order.

| Host operation | Contract |
| --- | --- |
| account_count() -> integer | Captured list extent. |
| loan(index: integer) -> integer | Signed captured principal. |
| address(index: integer) -> string | Canonical bank address. |
| number(index: integer) -> integer | Signed canonical account number. |
| annual_rate(index: integer) -> integer | Query the borrowed selected BankLoanTerms with this captured principal. No fallback. |
| schedule(next: integer) -> nil | Exactly once per event; next must exceed the preceding nonzero deadline and fit uint32. It may still precede processing time. |
| charge(index: integer, amount: integer, subject: string, body: string) -> nil | At most once per captured account. Amount must be 0..INT32_MAX; addition wraps in 32 bits. Stamp the producer and captured account/bank arguments. No live mutation. |

The ten existing [extended operations](../evidence/task-cpu-policy.md) retain
finite values, signed-int32 conversion and invocation-scoped handles. There is
no binary32-store extension here. The default and capped test provider declare
one million instructions, 65,536 host calls and an 8 MiB heap to handle 256 accounts.
A successful export returns nil and schedules one successor. Zero charges are
an explicit waiver. Invalid indices, duplicate charges, missing/repeated schedules,
bad text, dependency/provider/budget errors, stale handles and cancellation retire
the owner and discard the complete candidate. A custom failure never runs base.
Lua locals are not durable; no provider-state schema is supported by this rule.

The default Lua loop visits captured accounts in order and skips signed loans
at or below zero. For each positive principal it queries selected APR, converts
the percentage to binary64, then multiplies/divides with extended handles and
truncates to int32. A 100% rate skips multiplication. A 7200 loan incurs 419
under the Linux x86 arithmetic used by the default pack. Retail macOS 1.6.9
uses binary64 arithmetic and charges 420. Even a zero-interest positive
loan gets a notice. The 32-bit sum can wrap negative; the next default event
skips that principal. One successor advances the previous deadline by 2,592,000
native seconds after the loop, even when no account was charged.
[Native contract](../evidence/loan-interest.md).

Catalogs `org.hackerelite.base:loan-interest.subject` and `.body` retain native
wording. Body arguments are address:string, bank:string, account:integer,
interest:integer and loan:integer. The bank is an owned leaf recipe resolved in
the display locale. English subject/body lengths are checked against 127/32,768
bytes; the UI preflights its own locale. Custom keys require producer authority.
[The capped test fixture](../../tests/fixtures/rule-packs/org.example.loan-interest/manifest.json)
uses the same API to cap each account at five credits with its own text.

## L3b2 persisted loan-interest schedule

The [save contract](sessions.md#saves-and-compatibility) retains the deadlines
and insertion identities of all pending interest events in the
[ordered event queue](missions.md#scheduled-world-events). The first pending
interest event supplies the `loanInterestNext` view. Before a queue is prepared,
the legacy field supplies the nonzero uint32 deadline. Overdue and custom phases
remain valid.
Bodies 1..8 decode with an unknown deadline. Decoding and storage inspection run
no Lua, charges, clock advance or file writes. Encoding requires selected schedule
preparation. A restored known deadline is preserved even after provider selection changes.

prepareLoanInterestSchedule validates the v3 declaration and activates host-free
initialize only when the deadline is missing. Its integer result must be at or
after the supplied game date, nonzero and within uint32. Failure preserves input
and files. The default seeds midnight on the next native monthly 24th at or after
now, using thirty-day months. Exactly midnight stays pending; one second later
selects the next month. This is the explicit standalone new/legacy adaptation;
interactive native registration timing remains unmeasured. No past charges are guessed.

createSession and restored opening prepare missing state privately. Opening
retains exact original record bytes for its stale-publication check. Ordinary
save later persists the prepared deadline; merely opening never writes the upgrade.
The explicit storage-probe --save-current prepares missing state, while --load
remains read-only. Storage requires a quiescent directory.

## L3b3b live loan interest

SessionSecurity retains the same selected terms used by bank pages and one
BankLoanInterest borrower. Reset/replacement cancels both; retained commands keep
these owners alive. Opening activates the live rule even when a known deadline
skips initialize. Invalid modules fail before replacing the old session.

The shared dispatcher admits strictly due events after computer and recipient
mail work. Each pass detaches the due prefix; the existing conditional second
pass and world gate remain. Interest does not add a clock or unbounded catch-up.
BankLoanInterest::prepareEvent composes a private world from the detached state.
Known Player links select the exact current alias and additional Player values;
NPC accounts are never scanned. Older/unknown single-account histories retain
the existing current-account capture without discovering additional ownership.
Known lists must resolve and remain unique under financial integrity validation;
this deliberately rejects native missing/duplicate reference states.

Lua chooses eligibility, charge order, amount, notice keys and a successor for
each dispatch. Each dispatch reads the loans after earlier callbacks in the
batch and schedules from its own prior deadline.
C++ applies accepted loans to their actual owners and appends immediate PLAYER
notices in request order, at processing time with checked message identities.
From uses the captured bank-name recipe; raw sender uses the canonical saved
computer name. Changing initializer policy on reload cannot replace a saved name.
Only a legacy account without a canonical computer queries the initializer.
Names must be nonempty UTF-8 of at most 63 bytes. Cash, log pairs/holes, account
cursors, credentials, Player link order, NPC values and RNG remain unchanged.

Inbox capacity, identity range, names, invalid state, dependency failure or a
later event failure discard all staged changes, including earlier computer/mail
work. Publication rechecks the captured world, active owners and revision before
no-throw transfer of current/additional loans, inbox, mail cursor, deadline and
other accepted world fields. Consumed/stale/cancelled commands cannot publish.
Preparation and publication never write profile files.

Desktop retains its notification, Finance, reader, cue and disconnect preflight.
Presentation failure preserves live state and permits retry; gameplay failure
retires the owner. Interest uses the ordinary mail cue and adds no mission-success
cue. Account pages keep their strict native polling cadence.

The focused candidate check covers all native arithmetic vectors, 256-account
budgets, custom ordering, multiple banks/current aliases/NPC isolation, wrapping,
three default/custom codec/fresh-VM continuations and whole-event failure.
Session checks cover the shared gate/order, two passes, stale/cancelled commands
and rollback. [Recurring acceptance](../evidence/recurring-interest.md) covers
uninterrupted/default/capped saves, fresh-process continuation and existing single-
account Desktop views. [Finance selection checks](../../tests/finance.cpp) now
open saved additional accounts, select/dial independently and display charges to
all Player loans in a retained account page. The canonical
[selection contract](financial-world.md#current-account-selection-candidates)
owns this C++ publication. [Earned additional-account fine payment](../evidence/fines.md#earned-additional-account-payment)
now has its separate saved UI journey.

## L2a bank loan terms and C++ account view

Target org.hackerelite.base:bank.loan-terms requires behaviors-v1 and
bank-loan-terms-v1. It declares null state_schema and exactly
annual_rate(loan: integer) -> integer. The host supplies the exact signed-32-bit
principal, including negative values, and accepts a nonnegative signed-32-bit
whole percentage.
There is no float coercion, implicit percent division, account mutation or host
function. The default Lua rule uses inclusive thresholds 3000/7000/10000 for
20/40/70, then 100. Negative principals display the first tier, 20%. Runtime v262
records the signed input domain; base remains 0.1.0.
[Interest charging](#l3b1-loan-interest-candidates) has separate eligibility,
arithmetic and scheduling.

BankLoanTerms activates the selected rule through ContentSet::activate. Prepare
one owner with SessionOpening for created and restored sessions. Checked publish
transfers it to GameSession alongside state/clock/autosave; failed preparation or
publication preserves the old session. GameSession::bankLoanRate supplies the same
rule to game consumers and the account page. Closing a page cannot cancel or
reactivate it. Invalid results, execution errors, budget failure or cancellation
latch that owner inactive without fallback. The signed principal is passed to
the provider unchanged. Reset/logoff or a new published
session retires it. The VM owns its selected program after activation.

Providers must compute terms from the supplied principal. They receive no UI,
wall clock, RNG or storage access and declare no persistent state. VM locals are
not serialized; restore creates a fresh VM. Persistent provider state requires
an explicit supported schema and scheduling contract. This stateless query has
no gameplay timer. Custom percentages deliberately differ
from native; [the test fixture](../../tests/fixtures/rule-packs/org.example.loan-terms/manifest.json)
uses 17% through 3000, with the other thresholds unchanged. It uses the same
public activation/evaluation path as base content.

BankAccountPage owns fixed catalogs/layout, an immediate first poll, strict
whole-second >5 refresh, snapshots, Close/Escape, dialogs and staged publication
in C++. Desktop retains pause/access/connection and page replacement guards.
Each refresh evaluates terms from the captured loan and prepares balance/loan/APR
before replacing accepted text. Rule or formatting failure retains that text and
latches the page; preparation failure publishes no controls. UI-only failure
never cancels the session rule. Fixed owner/number, button identities and borrowed
callback lifetimes stay independent of translated text.

Retire desktop.bank-account, scripts/bank_account.lua, desktop-bank-account-v1,
start/advance/activate and seven hosts: present, field, balance, loan, update,
request and show_message. No presentation API replaces them. Base 0.94.0/runtime
v94 adds bank.loan-terms/bank-loan-terms-v1 and annual_rate. Six providers remain:
five game rules/data and one mixed Links controller. API 1, catalogs and saved
fields/schema/wire formats stay fixed. v93 sessions reject unchanged without a
converter; translation-only contributions preserve gameplay identity. Account
text remains under org.hackerelite.base:desktop.bank.account. and resolves through
CatalogSet, independent of terms selection. Replacements use explicit gameplay
selection; translations use catalog contributions. [Evidence](../evidence/bank-loan-terms.md)
records native/source contracts, error ownership and checks.

## Current-account loan repayment

Authenticate with the bank that holds the current Player account, open its
account page and choose **Repay loan**. Enter an amount in whole credits. The
form displays cash and principal when it opens. If either changes before
submission, reopen the form for the current amounts. A payment reduces cash
and principal equally and adds a receipt to the account statement. Regular
saves retain both balances and the receipt. The interest schedule continues
with the updated principal.

This standalone action requires both account read and management permission.
The authenticated account must match the current account in Finance and be
among the saved Player account links. Select another account in Finance before
paying its loan. Sessions without known Player links cannot use this action.

The selected host-free `org.hackerelite.base:bank.loan-repayment` provider
declares `bank-loan-repayment-v1`, null state schema and
`allows(amount: integer, cash: integer, principal: integer) -> boolean`.
The default accepts a positive amount up to both available cash and principal.
A replacement may decline a payment. C++ rejects provider approval outside
those bounds to protect cash and principal. Provider errors discard the attempt.

The session stages both debits and a paired type-1 account log. Publication
rechecks authority, session lifetime and the captured world after preparing the
result screen. A stale, cancelled or failed candidate leaves balances and logs
intact. Repayment uses the existing account save fields. It creates no transfer
investigation or separate scheduled event.

## Current-account loan borrowing

In the authenticated account view, choose **Borrow credits** to see the
available advance and request an amount in whole credits. Borrowing uses the
same read and management permissions and current Player account check as
[repayment](#current-account-loan-repayment). The default policy allows repeated
advances up to 3,000 credits in total outstanding principal, the upper bound of
the first standard APR tier. This limit is a standalone design choice. Interest
continues on its existing schedule and uses the resulting principal.

The selected host-free `org.hackerelite.base:bank.loan-borrowing` provider
declares `bank-loan-borrowing-v1`, null state schema and
`available(cash: integer, principal: integer) -> integer`. It returns the
maximum additional credits, including zero. C++ rejects negative results and
caps available credit at the signed-32-bit headroom of both cash and principal.
Negative principal has zero borrowing capacity. The same selected query
produces the displayed limit and checks the submitted amount.

An accepted advance adds the amount to cash and principal and appends a paired
statement receipt. Publication checks the captured account, world and authority
after preparing the result screen. Failed, cancelled or stale instructions
leave the account intact. The existing save fields retain both balances and the
receipt.
