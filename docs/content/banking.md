# Bank loans and interest

[Content pack contracts](../CONTENT_PACKS.md)

<a id="l3b1-loan-interest-candidates"></a>

## Loan-interest candidates

An interest rule requires `behaviors-v1`, `bank-loan-interest-v3`, a null
state schema and two exports, `initialize(now: integer) -> integer` and
`evaluate(deadline: integer) -> nil`. The bundled
[opening selector](#persisted-loan-interest-schedule) and
[live handler](../../packs/hacker-elite/src/game/bank/loan_interest_event.lua)
both choose `hacker-elite:bank.loan-interest`.

The owning [stateless event](sessions.md#stateless-pack-events) declares
`"event_effect": "loan-interest"`, which replacement handlers inherit. Packs
can register the same effect on their own events. The bundled handler uses
`pack-loan-interest-rule-v2`, which requires registration to call
`host.select_loan_interest(rule)`. Handlers declaring
`pack-loan-interest-rule-v1` alone retain feature-based access. Both versions
use `bank-loan-interest-staged-v1`. Call the selector once to prepare
settlement. Bare rule IDs resolve in the event's owning pack. Qualified IDs
can also name rules in the handler provider's pack. The host activates a rule on its first use
and when the target changes. It evaluates the rule at the saved event
deadline, including when the captured account list is empty. The resulting
notice recipes carry the selected rule target's catalog authority.

Preparation returns the proposed successor without changing loans or the
inbox. The handler calls `host.settle_loan_interest()` once to apply the
charges and ordered notices. C++ rechecks the captured accounts before
applying them. Unsettled preparation rejects the event. The charges,
notices and any `host.reschedule(date)` request publish together.

A pack's own event retains its owner, name and payload. Collecting on that
event leaves the built-in monthly event and its first pending deadline intact.
The completed queue requires at least one pending built-in interest event.
The [recurring compatibility selector](mission-scheduling.md#legacy-recurring-operations)
chooses the older interface from the handler's features. Older handlers
declaring `bank-loan-interest-staged-v1` call
`host.prepare_loan_interest()` and `host.settle_loan_interest()`.
With the earlier `bank-loan-interest-v3` contract,
`host.charge_loan_interest()` prepares and settles in one call.
A handler for the built-in event can use the original `host.apply()` and
`host.next_deadline()` without declaring a feature. Starting in runtime
v1255, each interface chooses the rule on preparation using the stateless
[legacy rule selector](../../packs/hacker-elite/src/game/bank/loan_interest_compatibility.lua).
It requires `loan-interest-rule-selector-v1` and exports `select() -> nil`.
Call `host.bind(rule)` once with a bare name in Hacker Elite or a qualified
name in Hacker Elite or the selector provider's pack. The bundled selector
binds `bank.loan-interest`.

The [account admission rule](../../packs/hacker-elite/src/game/bank/loan_interest_account_admission.lua)
`hacker-elite:bank.loan-interest-account-admission` requires
`loan-interest-admission-v1` and exports stateless
`admit(live, warm_up, registered) -> boolean`. The bundled rule admits
registered Player accounts during live dispatch. During opening it calls
`host.opening_accounts()` to read the selected
[opening policy](sessions.md#session-starting-date-and-world-warm-up).
The host exposes that query during the admission invocation and accepts it
only for opening events. A replacement can return false to evaluate the
interest rule with an empty account list and retain its successor calculation.
C++ rejects admission while registration is pending.

C++ captures up to 256 distinct admitted Player account references in saved list order.
Each has a signed-int32 loan and account number, a nonempty UTF-8 address of at
most 23 bytes, an authorized leaf bank-name recipe and any saved computer name.
Capture validation precedes execution and does not retire a healthy provider. Host indices are zero-based;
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
| charge(index: integer, amount: integer, subject: string, body: string) -> nil | Legacy provider operation. Stages the charge and invokes the Lua receipt rule. |

Providers that also require `bank-loan-interest-notice-v1` use these operations
in place of `charge`. They compose a notice for each staged charge before
starting the next account. The subject takes no arguments. Each operation
works on the private event candidate.

| Host operation | Contract |
| --- | --- |
| charge_account(index: integer, amount: integer) -> integer | Stage a charge once per captured account. Amount must be 0..INT32_MAX. Return the signed principal from the selected principal rule. The same bounds apply to the legacy operation. |
| notice(subject: string, body: string) -> nil | Select the catalog keys for the latest charge once. C++ stamps the producer target. |
| notice_text(name: string, value: string) -> nil | Add a named UTF-8 body argument. |
| notice_integer(name: string, value: integer) -> nil | Add a named integer body argument. |
| notice_bank(name: string) -> nil | Bind the captured bank's name recipe as a named body argument. |

A rule declaring `bank-loan-interest-result-v1` calls
`host.set_loan_after_interest(index, amount, resulting_loan)` in place of
`charge_account`. The resulting principal must fit signed int32. The amount
retains the same bounds as the older charge operation. The rule can alter
the resulting principal independently of the nominal charge and compose the
notice from both values.

The bundled delivery and legacy `charge` both use the
[principal rule](../../packs/hacker-elite/src/game/bank/loan_interest_principal.lua).
`hacker-elite:bank.loan-interest-principal` requires
`loan-interest-principal-rule-v1` and exports `apply(principal, amount) -> integer`.
The rule declares no state schema and receives no host operations. The
bundled rule adds the interest and wraps the result to signed 32 bits. The
host rejects results outside that range before publishing the event.

`hacker-elite:bank.legacy-interest-notice` requires `legacy-interest-notice-v1`
and exposes stateless `run(subject, body, address, account, interest, balance) -> nil`.
It receives the requested keys and the staged charge facts, and can use
`host.notice(subject, body)` and the named argument operations above. The
bundled rule shares its field mapping with the current interest provider.
The charging rule remains the catalog authority on the saved notice.

The body takes up to 32 unique argument names. The provider must supply all
arguments required by the selected keys. C++ validates each completed recipe
before returning any charges. The saved recipe and queue formats are shared by
all provider contracts.

A provider that also declares `bank-loan-interest-sender-v1` can call
`host.has_computer_name(index)` and must supply a third argument to `host.notice`.
Use `"saved"` for the captured computer name or `"initializer"` to ask the
selected initializer for the bank's raw name. Use `"selected"` to invoke the
shared [sender rule](../../packs/hacker-elite/src/game/bank/loan_interest_sender.lua),
`hacker-elite:bank.loan-interest-sender`. The bundled interest provider and
providers that omit a sender both use the shared rule.

The sender rule requires `loan-interest-sender-rule-v1` and exports
`source(has_saved_name: boolean) -> string` with a null state schema. Return
`"saved"` or `"initializer"`. The bundled rule chooses the saved name when
present and otherwise selects the initializer. The owner caches the
validated choice separately for each input, using a fresh instance on its
first use. An unknown source, missing requested saved name or invalid name
rejects the event.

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
loan gets a notice. Lua selects the subject and body keys and binds the address,
bank name, account number, interest and new balance. The 32-bit sum can wrap
negative. The next default event skips that principal. One successor advances the previous deadline by 2,592,000
native seconds after the loop, even when no account was charged.
[Native contract](../evidence/loan-interest.md).

Catalogs `hacker-elite:loan-interest.subject` and `.body` retain native
wording. Body arguments are address:string, bank:string, account:integer,
interest:integer and loan:integer. The bank is an owned leaf recipe resolved in
the display locale. English subject/body lengths are checked against 127/32,768
bytes; the UI preflights its own locale. Custom keys require producer authority.
[The capped test fixture](../../tests/fixtures/rule-packs/org.example.loan-interest/manifest.json)
uses the same API to cap each account at five credits with its own text.

<a id="l3b2-persisted-loan-interest-schedule"></a>

## Persisted loan-interest schedule

The [save contract](sessions.md#saves-and-compatibility) retains the deadlines
and insertion identities of all pending interest events in the
[ordered event queue](mission-scheduling.md#scheduled-world-events). The first pending
`hacker-elite:loan-interest` event in queue order supplies the
`loanInterestNext` view, including after a clock shift or settlement. Before
queue preparation, the legacy field supplies the nonzero uint32 deadline.
Overdue and custom phases remain valid. The save reader converts historical
loan-interest rows to stateless pack events in place, preserving date, sequence
and queue order. The next save writes the pack event format.
Bodies 1..8 decode with an unknown deadline. Decoding and storage inspection run
no Lua, charges, clock advance or file writes. Encoding requires selected schedule
preparation. A restored known deadline is preserved even after provider selection changes.

For a missing deadline, new-session and restore preparation activate
[`hacker-elite:bank.loan-interest-opening`](../../packs/hacker-elite/src/game/bank/loan_interest_opening.lua).
The selector requires `bank-loan-interest-opening-v1` and exports stateless
`select() -> nil`. It calls `host.bind(rule)` once. A bare rule ID resolves in
the selector target's pack. A qualified ID can also name a rule in the
selector provider's pack. The host validates the selected rule and invokes
its host-free `initialize(now)` export. A known deadline skips both
activations.

The result must be nonzero, fit uint32 and be at or after the supplied game
date. Cancellation or failure discards the private candidate. The bundled
rule seeds midnight on the next native monthly 24th at or after now, using
thirty-day months. Exactly midnight stays pending. One second later selects
the next month. This is the standalone adaptation for new and legacy
profiles. Interactive native registration timing remains unmeasured.

createSession and restored opening prepare missing state privately. Opening
retains exact original record bytes for its stale-publication check. Ordinary
save later persists the prepared deadline; merely opening never writes the upgrade.
The explicit storage-probe --save-current prepares missing state, while --load
remains read-only. Storage requires a quiescent directory.

<a id="l3b3b-live-loan-interest"></a>

## Live loan interest

SessionSecurity retains the same selected terms used by bank pages and one
BankLoanInterest borrower. Reset/replacement cancels both; retained commands keep
these owners alive. The live rule activates when the event first selects it.
A rule failure rejects the enclosing world candidate.

The shared dispatcher admits strictly due events after computer and recipient
mail work. Each pass detaches the due prefix; the existing conditional second
pass and world gate remain. Interest does not add a clock or unbounded catch-up.
BankLoanInterest::prepareEvent composes a private world from the detached state.
Known Player links select the exact current alias and additional Player values;
NPC accounts are never scanned. Older/unknown single-account histories retain
the existing current-account capture without discovering additional ownership.
Known lists must resolve and remain unique under financial integrity validation;
this deliberately rejects native missing/duplicate reference states.

Lua chooses eligibility, charge order, amount, notice text and sender source,
and a successor for each dispatch. Each dispatch reads the loans after earlier
callbacks in the batch and schedules from its own prior deadline.

[`bank.loan-interest-settlement`](../../packs/hacker-elite/src/game/bank/loan_interest_settlement.lua)
requires `loan-interest-settlement-v1` and exports stateless `run(count) -> nil`.
The handler sees the prepared charges in request order, numbered from one.
It calls `host.apply_loan(index)` once for each charge before its
`host.deliver_receipt(index)` call. The bundled rule alternates the two
operations in charge order. Replacements can choose another receipt order.
Missing, duplicate or premature effects discard the private world update.
C++ checks account ownership and writes the accepted loans and notices into the
candidate. Older content selections without the settlement rule apply the
charge and its receipt in request order. The displayed From uses the captured
bank-name recipe. The raw sender must be nonempty UTF-8 of at most 63 bytes.
Cash, log pairs/holes, account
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

<a id="l2a-bank-loan-terms-and-c-account-view"></a>

<a id="bank-loan-terms-and-c-account-view"></a>

## Bank loan terms and account overview

Target hacker-elite:bank.loan-terms requires behaviors-v1 and
bank-loan-terms-v1. It declares null state_schema and exactly
annual_rate(loan: integer) -> integer. The host supplies the exact signed-32-bit
principal, including negative values, and accepts a nonnegative signed-32-bit
whole percentage.
There is no float coercion, implicit percent division, account mutation or host
function. The default Lua rule uses inclusive thresholds 3000/7000/10000 for
20/40/70, then 100. Negative principals display the first tier, 20%.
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

### Account overview

Finance and authenticated customer accounts request `bank.account-overview`.
The [game entry](runtime.md#game-entry) selects the
[account view](../../packs/hacker-elite/src/ui/screens/bank_account.lua)
(`hacker-elite:bank-account`), forwards control actions, maps Escape to
`escape` and reports `other` to the tutorial.

The [form](runtime.md#sheets-and-forms) receives eight extra arguments in order.
`bank` and `owner` are display strings.
`number`, `balance`, `loan` and `rate` are integers. `repay` and `borrow` say
which loan forms the customer can open. The view chooses layout, catalog
patterns, tooltips and controls. `handle(state, action, running, repay, borrow)`
requests `menu` with `bank.customer-menu` or an offered `repay` or `borrow`
with an empty argument. Older views can still use an empty `menu` argument.
Close returns to management. Escape does so while running.

The [account source](../../src/app/bank_account.cpp) reads immediately on
entry and supplies the checked values to the
[shared form scheduler](runtime.md#sheets-and-forms). The view requests six
whole UI seconds with `host.refresh_after`, preserving the native
strictly-greater-than-five check. The
[Lua poll policy](runtime.md#sheets-and-forms) decides whether an update
requests a fresh balance and loan snapshot. The host checks the account
identity, evaluates the selected APR and starts the next interval when
publication succeeds.

F5 resolves the entry again and preserves the account, the offered loan
actions and the last accepted amounts without querying terms. A failed
reload leaves the old view active. Failed entry publishes no controls.
A failed poll retains the displayed values and stops updates and actions.
The form cannot replace the session's loan rule.

## Current-account loan repayment

Open the authenticated current Player account and choose **Repay loan**. The
default accepts positive payments in 100-credit steps or the full remaining
principal, including a remainder below 100. A payment reduces cash and
principal by the same amount. Cash may become negative within the signed
32-bit range. The default restores one point of credit rating per complete 100
credits repaid.

This action requires both account read and management permission. The
authenticated account must match the current Finance account and appear in
the saved Player links. Select another account in Finance before paying its
loan. Sessions with unknown Player links cannot use this action.

The selected host-free `hacker-elite:bank.loan-repayment` provider
declares `bank-loan-repayment-v2`, null state schema and two exports:

- `allows(amount: integer, cash: integer, principal: integer) -> boolean`
- `credit_change(amount: integer) -> integer`

## Current-account loan borrowing

Choose **Borrow credits** from the same authenticated account view. The form
quotes the additional credit available in 100-credit steps. The default sets
the available advance to 100 times the saved credit rating and removes one
rating point per 100 credits advanced. An advance adds its amount to cash and
principal, including when the existing signed principal is negative.

The selected host-free `hacker-elite:bank.loan-borrowing` provider
declares `bank-loan-borrowing-v2`, null state schema and two exports:

- `available(cash: integer, principal: integer, credit_rating: integer) -> integer`
- `credit_change(amount: integer) -> integer`

The default borrowing and repayment rules share the pack's
[credit-unit module](../../packs/hacker-elite/src/game/bank/credit_units.lua).
The host bounds the selected availability by signed balance and principal
headroom. It passes that ceiling to the stateless, host-free
[hacker-elite:bank.loan-quote](../../packs/hacker-elite/src/game/bank/loan_quote.lua)
provider. This rule exports two operations:

- `compose(ceiling: integer) -> integer` returns the amount to show, within
  zero and the ceiling. The default rounds down to a 100-credit step.
- `allows(amount: integer, principal: integer, borrowing: boolean) -> boolean`
  selects permitted increments for a borrowing or repayment. The default
  uses 100-credit increments and admits full repayment of a smaller
  remainder. Repayment must also satisfy its selected admission rule.

Submitting a loan re-evaluates the selected rules. Negative availability,
out-of-range quotes, and provider failures discard the attempt. Both v2
operation contracts require the additional credit export. Old v1 replacements
need updating before use. Packs that change increments can replace the
corresponding payment text to explain their terms.

Both actions use the [payment view](financial-world.md#customer-transfer-controls)
with a single amount editor. The default accepts a positive signed-32-bit
integer written as decimal digits. Return submits the form. A paused session
cannot submit a loan. Both forms reject a changed account or rating after opening. Accepted actions
stage cash, principal, credit rating and the visible/original statement receipt.
C++ guards amounts, signed balances, nonnegative repayment principal and the
saved rating range of 0–65,535. Publication rechecks authority, cancellation
and the captured world after preparing the result screen. Existing save
fields retain the result and the scheduled interest event uses the updated
principal when due.

The standalone forms use typed amounts and immediate confirmation. The
[evidence record](../evidence/bank-loan-terms.md) describes the
native staged controls and settlement.
