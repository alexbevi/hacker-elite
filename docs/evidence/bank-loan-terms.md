# Bank loan terms and C++ account view

Selected bank.loan-terms owns the rate decision independently of a page.
BankAccountPage is a fixed C++ view. Interest charging has its own rule and
publication contract.

## Native reference

Read-only reinspection uses /Users/alex/Uplink.gpr, exact program
/Linux/uplink.bin.x86, x86:LE:32:default/gcc, base 0x08048000, imported SHA-256
ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
AccountScreenInterface::Update and NotificationEvent::AddInterestOnLoans retain
revision 1792877132011:770c9b27:4, unsaved false. No database mutation or native
execution was performed.

| Qualified Linux anchor | Recovered contract |
| --- | --- |
| AccountScreenInterface::Create 0x0808a4a0 | Resolve the authenticated account; fixed title/subtitle, four heading/value pairs, APR and OK. Owner and signed decimal number replace placeholders immediately. Reset last poll and call Update before returning. |
| AccountScreenInterface::Update 0x0808a0a0 | Read balance/loan without mutation; set decimal captions and (%d%% apr). Poll only when last time +5 is strictly less than current time; resample time after the poll. |
| Update 0x0808a0bd/0x0808a0bf | CMP current time against last+5, signed JLE skips the refresh at equality. |
| Update 0x0808a170..0x0808a18b | Signed CMP/JLE at 3000 and 7000, then CMP/JG at 10000. Inclusive tiers return 20%, 40%, 70%; larger loans return 100%. Negative signed loans take the first tier and display 20%. |
| CloseClick 0x0808ab00 / EscapeKeyPressed 0x0808ab70 | Follow configured next page unless -1; Escape calls CloseClick. |

[Earlier evidence](bank-account.md) records owner/account-number identity, exact
geometry, generated page-12 to page-3 mapping and current-account grant. This
slice preserves those contracts. It retains the source immediate-first-poll
adapter and unsigned whole-second UI milliseconds, including millisecond wrap.
It does not reproduce native signed epoch overflow or wall-clock adjustment.
Desktop still gates later updates/input on positive speed. General account
records/security and missing-account fallback are not invented here.

## Native loan management

A read-only check of the same Linux x86 executable used exact program
`/Linux/uplink.bin.x86`, SHA-256 as above, and Ghidra revision
`1792877132011:0c9fe5fc:15` with unsaved changes already present. The stock
bank menu opens a separate Loans page. Account overview remains a read view.

`LoansScreenInterface::Create` at `0x080a1f80` registers the two adjustment
callbacks and Close. Increase (`0x080a2e20`) and Decrease (`0x080a2a80`)
preview changes in steps of 100 credits. Increase limits the staged advance
to 100 times the account owner's credit rating. Decrease floors the previewed
principal at zero and does not check the cash balance. Both need a visible
page and a resolved account owner.

`LoansScreenInterface::CloseClick` at `0x080a31e0` applies a nonzero staged
adjustment to the same account's balance and principal. It changes the owner's
credit rating by the negative of the adjustment divided by 100 and follows
the configured return page. `Rating::ChangeCreditRating` at `0x08166610`
updates that rating. The page's `Remove` callback at `0x080a1eb0` only
removes controls. These are static observations for this binary.

The standalone [repayment](../content/banking.md#current-account-loan-repayment)
and [borrowing](../content/banking.md#current-account-loan-borrowing) rules use
the observed loan and credit-rating arithmetic. The standalone forms take a
typed amount, commit on submission and add a statement receipt under the
authenticated current account. The forms are a separate presentation and
transaction boundary. C++ rejects results outside standalone save bounds.

## Game rule and view boundary

[Default Lua](../../packs/hacker-elite/src/game/bank/loan_terms.lua) owns only
the recovered loan-rate thresholds. Target hacker-elite:bank.loan-terms
requires bank-loan-terms-v1 and declares null state_schema with exactly
annual_rate(integer) -> integer. No hosts, catalogs, clock or RNG are exposed.
Input principal is the exact signed int32, including negative values. Output
whole percentage must be nonnegative int32; no implicit float coercion or
division. Custom rates may exceed 100 within that integer
range; UI text preparation must still succeed. That extension bound is a new API
choice, not native arithmetic recovery. Stateful terms are outside this contract;
VM locals are not persisted. [Interest transactions](loan-interest.md) retain
their own eligibility, arithmetic and schedule. Their nonpositive-loan skip is
independent of the displayed APR.

[BankLoanTerms](../../src/game/bank_loan_terms.cpp) activates selected base/custom
providers through ContentSet::activate. SessionOpening prepares one owner for
created/restored sessions before storage/publication. GameSession receives it only
after checked publish. Session completion/save preserves the owner; reset/logoff
retires it. GameSession::bankLoanRate exposes it independently of a view.
Execution/result/budget/cancellation failures latch the rule without fallback;
valid signed principals reach the provider without clamping.
A page cannot revive a failed rule by reopening. The VM owns its program after
activation; restored sessions create fresh VMs and do not serialize Lua locals.

[BankAccountPage](../../src/ui/bank_account.cpp) owns fixed base catalog IDs,
layout, tooltips, immediate/strict polling, snapshots and Close/Escape. Each
eligible poll evaluates the captured loan, prepares all balance/loan/rate text and
captions, then publishes. Failure retains accepted text and latches the page;
initial preparation failure publishes no controls. UI-only failures/cancellation
never cancel the game-owned rule. Borrowed callbacks, foreign-control checks,
shared dialogs, transient bank access, paused updates and Desktop replacement
remain under their existing C++ owners.

Runtime v262 removes the C++ negative-principal rejection; base remains 0.1.0.
No new behavior, host, export, text, save field or schema is introduced. The
retired desktop.bank-account UI API remains unavailable. The
[pack contract](../content/banking.md#l2a-bank-loan-terms-and-c-account-view) owns
the input/output contract, and [terms provenance](content-origins.json) maps the
rule. The [custom fixture](../../tests/fixtures/rule-packs/org.example.loan-terms/manifest.json)
uses 17% through 3000, deliberately differing from native.

## Checks and limits

[Lua rate cases](../../tests/lua/game/bank/loan_terms_test.lua) verify the default
thresholds, signed extremes and custom introductory rate without a view.
[Rule/account checks](../../tests/bank_account.cpp) cover signed argument transport,
invalid results and declarations, host and budget errors, module failures,
cancellation and latched failure. Translation-only selection preserves gameplay identity. GameSession
supplies custom terms before page creation and after page cancellation. A failed
replacement preparation preserves live state and selected terms. The same
C++ page displays default/custom negative-loan rates. Authenticated customer
polling retains an INT32_MIN loan and 20% APR without changing Finance money.
Translation resolution, actual text/tooltip preparation
failures, foreign registrations and first/later rule errors retain rollback and
scoped lifetime. [Bank flow](../../tests/bank.cpp) retains dial/menu/overview,
OK/Escape/dialog guards, immediate/strict/paused polls, all APR boundaries and
English/en-xa painting. Public fixtures contain no retail assets.

Synthetic rule/view checks do not establish multi-account interest dispatch,
native save import, physical input/IME, audible output or native gameplay parity.
[Recurring interest](recurring-interest.md) has its own saved-continuation checks.
