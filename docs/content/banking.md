# Bank loans and interest

[All content contracts](../CONTENT_PACKS.md). Read only the affected domain.

## L3b1 loan-interest candidates

Target org.hackerelite.base:bank.loan-interest requires behaviors-v1 and
bank-loan-interest-v2, null state_schema,
`initialize(now: integer) -> integer` and
`evaluate(loan: integer, deadline: integer) -> nil`. L3b2 adds the host-free
initializer described below. BankLoanInterest activates
it through ContentSet::activate. Its borrowed ContentSet and BankLoanTerms must
outlive it and come from the same prepared selection. The rule evaluates one
already-admitted event. It does not inspect current time or publish game state.

C++ supplies a signed-32-bit loan, nonzero uint32 prior deadline,
canonical address/account number and producer-owned bank name. The account number
is signed int32, address is nonempty UTF-8 of at most 23 bytes, and the bank
name must be a valid leaf SessionText. Caller rejection precedes execution and
does not retire a healthy rule. Captured text must remain valid for the synchronous
call; returned recipes own their values and bank reference.

| Host operation | Contract |
| --- | --- |
| annual_rate() -> integer | Invoke the borrowed selected BankLoanTerms for this input loan. No duplicate tier table, implicit default activation or fallback. |
| schedule(next: integer) -> nil | Exactly once; next must exceed the preceding deadline and fit uint32. It may still precede processing time during catch-up. |
| charge(amount: integer, subject: string, body: string) -> nil | At most once; amount and resulting loan must be nonnegative signed-32-bit values. C++ checks the addition and stamps the producer target and canonical text arguments. No loan, cash, log or inbox write occurs here. |

The ten existing [extended arithmetic operations](../evidence/task-cpu-policy.md)
are available only during evaluation, with the same finite values, signed-32-bit
integer conversion and expiring handles. There is no binary32-store extension in
this context. A successful call must return exactly one nil and schedule exactly
one successor. No charge explicitly waives this event; it must not call a default
provider. Module-scope host use, repeated/missing effects, stale numeric handles,
range/text failures, rate dependency errors, budget errors and cancellation
retire this owner and discard its candidate. There is no partial result or retry
through the same failed owner. Invalid current caller input alone does not latch it.

Captured loans and account numbers are signed int32. The annual-rate query
receives that principal without clamping. The default Lua interest provider
skips loans at or below zero, obtains the selected annual rate,
converts percent to a binary64 fraction, multiplies/divides with extended handles
and truncates to an integer. A 100% rate skips multiplication. It emits a notice
even for a zero-truncated positive charge, then advances the previous deadline
by 2,592,000 native seconds. [Native evidence](../evidence/loan-interest.md) establishes
these computations and effects. A 7200 loan incurs 419, preserving the missing
binary64 product store. Native overflowing additions are deliberately unsupported.

Default catalog IDs org.hackerelite.base:loan-interest.subject and
org.hackerelite.base:loan-interest.body retain the native notice. Subject is plain;
body uses named address:string, bank:string, account:integer, interest:integer and
loan:integer arguments. Numeric patterns use integer formatting without grouping.
The bank argument is a leaf producer reference resolved in the display locale.
C++ validates English formatting and subject/body lengths of 127/32768 bytes before
returning the candidate; the eventual UI owner must still preflight its locale.
Custom keys must be authorized by the selected provider. Raw sender facts are
not derived from translated text; final inbox metadata belongs to publication.

[The capped-charge test fixture](../../tests/fixtures/rule-packs/org.example.loan-interest/manifest.json)
uses this public API to cap each charge at five credits and select its own text.
The independent annual-rate example also affects default charge calculation.
These are deliberate custom differences, not native behavior.

L3b1 introduced the eighteenth provider under base 0.122.0/runtime v121.
L3b2 adds the initializer and body 9. Saved fingerprints remain diagnostic;
canonical state
and references must still validate against the active selection. No required
provider-state schema is enabled. Lua locals are not durable state.
Providers must derive outcomes from supplied canonical facts; a private counter
cannot be used as a substitute for persisted game state.

## L3b2 persisted loan-interest schedule

Bodies 9 and 10 store the pending type-9 deadline in loanInterestNext. Current
body 20 uses the [ordered schedule](missions.md#scheduled-world-events) when prepared. Body 9 requires loan_interest_next as a nonzero unsigned-32-bit
integer. Missing/null/zero/negative/floating/string/boolean/out-of-range values
reject. Any representable nonzero date is allowed, including overdue dates and
custom phases. Current-format errors must not be treated as older unknown state.
The normal encoder rejects an unprepared unknown deadline and writes body 28.

Bodies 1..8 retain an unknown deadline on decode. Record decoding and
SessionStorage::load perform validation/selection only: no Lua, seeding, date
advance, charge or file write. The read-only probes show null for this unknown
state. Selected preparation is a separate operation. The explicit storage-probe
--save-current command prepares a missing deadline before writing; --load does not.

prepareLoanInterestSchedule checks the selected v2 declaration, copies the
candidate and activates initialize only if the deadline is missing. The initializer
receives current game serial time and no host functions, UI, RNG or storage. It
must return exactly one integer at or after that time, nonzero and within uint32.
Host use, wrong output, budget/error/cancellation or an unrepresentable successor
fail without replacing the caller or writing files. Known deadlines skip module
execution and initialization, even when overdue or a newly selected provider
would choose a different phase. Invalid known zero is rejected rather than seeded.

The default seed is the first native monthly 24th at midnight at or after current
world time. Exactly that instant remains pending until strict due admission;
one second later seeds next month's 24th. Native thirty-day months and year carry
are retained. This is an explicit standalone new/legacy policy: the simplified
warm-up never saved an event queue, and native interactive first-paid-date timing
remains unverified. No historical charges are guessed. Custom providers may choose
a different valid seed; it is saved once, independently of future selections.

createSession applies this after chosen start time and existing world preparation.
prepareSession fills older missing state in its private opening candidate. It
retains exact selected record bytes for the stale-publication comparison, so it
never re-encodes an unprepared older record or writes it merely to inspect/open.
A successful later ordinary save persists the chosen deadline in body 10; restart
preserves it. Prepared openings are still checked against the current stored
bytes before publication. Storage still requires a quiescent directory.

Base 0.123.0/runtime v122 require bank-loan-interest-v2 and retire v1. The new
initialize export changes the execution contract; existing evaluate hosts/numeric
patches stay fixed. Eighteen providers remain, with no required provider-state
schema or saved Lua locals. Default/custom examples and fixture dependency pins
advance together. The one canonical deadline suffices; no generic event queue or
provider counter is introduced for this rule.

L3b3b now supplies [live shared-world publication](#l3b3b-live-loan-interest).
L3c's recurring default/custom uninterrupted/restart/UI proof stays open.

## L3b3b live loan interest

SessionSecurity, the existing shared world owner, retains one BankLoanTerms and
one BankLoanInterest for the selected session. The interest rule borrows those
same terms used by GameSession::bankLoanRate and the account page. A prepared
world command retains this owner, so terms outlive interest even after reset or
replacement. Reset/replacement cancels both. Opening must activate the selected
live rule even when a known deadline skips seed initialization; invalid live
modules fail preparation before replacing the old session.

GameSession::prepareWorldUpdate first prepares the existing computer and recipient
mail work. Only an admitted shared world update dispatches events. The C++ event
mechanism compares current serial time strictly after the saved pending date.
Interest joins generation in the [shared queue](missions.md#scheduled-world-events); the
conditional second pass applies to that queue, not separately to each rule. Lua owns
eligibility, charge calculation/text and successor selection; C++ does not impose
a monthly period on custom output. Each pass uses the updated candidate loan.
Zero-loan events still advance the deadline. Positive zero-truncation charges
still create a notice. No additional clock or unbounded catch-up loop is added.

Each charge appends immediate PLAYER inbox mail after recipient responses, with
the current processing date, next checked message identity, the bank's name
reference for displayed From, the selected subject/body recipes and the accepted
canonical computer_name fact as raw sender. Unknown/raw-name failures, exhausted
identities, a full 256-message inbox and invalid resulting state reject the whole
candidate. A later pass failure discards earlier charges and earlier computer/
recipient effects. Such dispatch errors retire the interest owner; no default
provider runs after custom failure. Cash, logs, RNG and mission completion are
unaffected by interest. Earlier computer/mail effects retain their own semantics.

Publication rechecks the whole captured record, excluding save generation, plus
live owner/revision and active security/mail/interest/terms rules. Stale, consumed,
cancelled or failed candidates cannot publish. One no-throw commit transfers
loan, inbox, mail identity and next deadline with the other accepted world fields.
Preparation/publication never writes profiles; normal save/autosave/logoff owns
storage. Computer-only Update rejects pending mail or due interest, including a
held command whose inputs changed, so it cannot consume their shared gate.

Desktop uses its existing notification, Finance, Status, cue and disconnect
preflight. A collision, unsupported glyph or other preflight failure preserves
all live world fields and publishes no cue; fixing presentation allows retry.
Interest contributes no mission-success cue. Its new inbox row uses the normal
mail-arrival cue and existing reader. Cached account values keep their native
strict polling cadence; this slice does not force an early page refresh.

No Lua export/host, feature, catalog ID, saved field or schema changes. Base
0.124.0/runtime v123, eighteen providers, body 9 and numeric patches remain.
The capped-interest and annual-rate examples use this same live path. L3c now
compares complete default/capped records over four boundaries with matched saves
and fresh session/VM restores before and after events. Separate OS processes
resume events five and six against uninterrupted snapshots. Adding a catalog
contributor changes display text without changing world bytes or gameplay digest.
Existing Desktop bank/account/mail navigation displays retained loans, a live
fifth charge and its localized notice, then displays them after another restore.
Current record/opening/error/publication contracts cover failure and unsupported
state independently. See [recurring acceptance](../evidence/recurring-interest.md).
The stateless default and cap need the canonical loan/deadline, not saved Lua
locals. Stateful replacements still require an explicit supported schema contract;
this result does not make arbitrary provider schemas supported. L4 inventory and
native runtime, physical/listening, localization and platform gates remain.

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
