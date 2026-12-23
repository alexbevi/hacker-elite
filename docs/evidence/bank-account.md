# Read-only bank account overview

The authenticated current-account grant opens native bank page 12.

## Native identity and contract

Fresh MCP reads identify project Uplink and exact `/Linux/uplink.bin.x86`,
x86:LE:32:default/gcc, base 0x08048000, analyzed and idle with 6710 functions.
Program options and the disk agree on SHA-256
ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
Decompilation reports saved revision 1792877132011:770c9b27:3, unsaved false.
Manager status/instances identify ready GUI PID 9614; doctor retains its
basename/qualified-program mismatch. MCP metadata independently proves program
identity. The process's open database paths under `/Users/alex/Uplink.rep`
confirm `/Users/alex/Uplink.gpr`. No annotations or native execution occurred.

| Qualified Linux anchor | Recovered behavior |
| --- | --- |
| WorldGenerator::GeneratePublicBankServer 0x08157500 | View Account selects page 12. Company is the main title, subtitle is View account and next page is 3. |
| AccountScreenInterface::Create 0x0808a4a0 | Resolve the authenticated record's Account Number to its BankAccount. Title/subtitle bounds are 80,60,350,25 and 80,80,350,20. Four headings at x70,y150+25*i,w100,h15 are Account Name, Account No., Balance, Loan, with recovered tooltips. Values start x190, same y/h, owner width200 and other widths100. Loan rate is 300,225,80,15. |
| BankAccount::SetOwner 0x08108180 / BankComputer::CreateBankAccount 0x08109500 | Human owner is copied to BankAccount+4 and displayed from that field. Account number at +200 is distinct. The authenticated Record Name identifies the account number, as proved in the preceding bank-menu slice. |
| AccountScreenInterface::Create 0x0808a4a0 | Initially register Accessing... for four values, then replace owner and signed decimal number immediately. Null account gives Unknown identity fields. OK is at 150,300,100,15, tooltip Return to the account management screen. Reset last poll to zero and invoke Update before returning. |
| AccountScreenInterface::Update 0x0808a0a0 | If last wall-clock second +5 is strictly less than current time, replace signed decimal balance and loan and format (%d%% apr). Then resample time for last poll. Missing account leaves placeholders but advances last poll. |
| Update disassembly 0x0808a0bd / 0x0808a170 | JLE skips polling at five seconds. Signed comparisons include loan 3000 at 20%, 7000 at 40%, 10000 at 70%, and larger loans at 100%. No balance/loan mutation or interest calculation occurs. |
| CloseClick 0x0808ab00 / EscapeKeyPressed 0x0808ab70 | Close follows the configured next page unless -1. Escape invokes the same close path. The generated account page returns to management page 3. |

Native assertions for missing computer/record and the Unknown/null-account branch
are not mapped to fabricated standalone accounts. Entry requires a validated account.
The source uses an explicit first-poll flag to make creation immediate even at
small UI uptime, then unsigned whole-second differences with strict >5 timing.
Standalone preserves that source adaptation using UI milliseconds, including its
wrap behavior. It does not claim to reproduce native signed epoch overflow or
clock adjustments. Desktop gates later polls on positive session speed.

## Standalone and pack mapping

The [account overview](../content/banking.md#account-overview) follows page 12
for both the legacy Finance route and authenticated customer access. The
[Lua form](../../packs/hacker-elite/src/ui/screens/bank_account.lua) selects
the heading, labels, tooltips and value patterns under `desktop.bank.account.`.
Owner and account number stay fixed while balance, loan and APR refresh
together. Signed amounts have no currency suffix or digit grouping. The rate
is already a whole percentage. [Loan terms](bank-loan-terms.md) supplies
that percentage independently of the view.

The adapter validates the account and publishes the form through the shared
renderer. A rejected page change preserves the previous page and grant.
A connected save alone supplies no live grant. The form can request navigation
but cannot change money or persist state.

## Verification boundaries

[Account checks](../../tests/bank_account.cpp) cover selected terms, translation,
poll failure, cancellation and foreign controls. [Bank flow](../../tests/bank.cpp)
exercises dialling, management, OK, Escape, immediate and paused polling,
the strict deadline, APR boundaries and English/en-xa painting.
[Customer checks](../../tests/lua/scenarios/bank_menu.lua) change the balance between
polls and reload both invalid and replacement views. The replacement requests
a shorter interval to distinguish the pending deadline from the following one.

These synthetic checks do not establish native interactive, raster, physical
input or audible parity. The custom 17% APR differs deliberately from native.
