# Read-only bank account overview

Historical mixed API; [L2a](bank-loan-terms.md) replaces it with session-owned
loan terms and a fixed C++ view.

M11b3d3 implements native bank page 12 behind the existing current-account grant.
[Nine reference paths](../source-revisions/2026-11-05-bank-account.json) identify
read-only ScummVM revision 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e.
The original inventory and checkout remain unchanged.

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
are not mapped to fabricated standalone accounts. Accepted current-account entry
already validates this one modeled account. General records/security remain absent.
The source uses an explicit first-poll flag to make creation immediate even at
small UI uptime, then unsigned whole-second differences with strict >5 timing.
Standalone preserves that source adaptation using UI milliseconds, including its
wrap behavior. It does not claim to reproduce native signed epoch overflow or
clock adjustments. Desktop gates later polls/input on positive session speed.

## Standalone and pack mapping

`desktop.navigation` uses the new desktop-bank-pages-v1 host show_bank(account/menu)
only with the existing transient bank grant. Page replacement prepares controls,
text and the first draw before retiring the old remote. Failure preserves the old
menu/account, grant, route and local pane. Accepted page changes preserve the grant;
dial/reset/disconnect and other remote replacements revoke it. Connected saved
state alone still grants nothing. Expanded mode collapses on accepted replacement.
A pending dial retains the old account presentation until its remote is replaced.

`org.hackerelite.base:desktop.bank-account` is transient and activated through
ContentSet. Lua owns first/strict polling, APR thresholds, presentation IDs and
menu-return intent. C++ snapshots current balance/loan for each call, formats typed
arguments and owns geometry, rendering, registration and dialog lifetime. Human
owner and number are fixed at creation. No account mutation or storage host exists.
There is one active rule; errors retain accepted text, cancel once and discard
attempts without fallback. Initial-poll failure rejects the whole page.

Eighteen English/en-xa keys under desktop.bank.account. cover heading, subtitle,
owner/number/balance/loan/APR patterns, loading, OK and four heading/tooltip pairs.
Dynamic company text remains producer-owned; account number remains a protocol
value. ICU patterns disable digit grouping and preserve native suffixes: balance
and loan have no c suffix, rate is already a whole percentage. Custom providers
can replace policy/catalogs and suppress actions within the same validated hosts.
[Pack contract](../CONTENT_PACKS.md#implemented-m11b3d3-account-overview) defines
that new API independently of Ghidra findings.

Base 0.46.0/runtime org.hackerelite.lua-5.5.1.v46 capture bindings and behavior.
API 1, Lua/numeric patches, dependencies, save fields/schemas/wire formats remain
fixed. Earlier gameplay identities reject read-only; translation-only changes
retain gameplay compatibility. [Provenance](../../packs/org.hackerelite.base/provenance/bank-account.json)
records script/text ownership.

## Verification boundaries

[Account checks](../../tests/bank_account.cpp) cover selected policy/catalogs,
preparation/poll/action errors, suppression, feature dependencies, cancellation
and foreign-control rollback. A connected-bank route without a grant rejects
show_bank and retains the accepted remote. [Bank flow checks](../../tests/bank.cpp) exercise
real dial/menu/overview/OK/Escape, immediate/strict/paused polling, APR boundaries,
shared local lifetime and full-frame painting in English/en-xa. Frontend checks
exercise actual delivery and unchanged profile bytes/mtimes. Default/native
comparisons remain separate from deliberate custom 17% APR behavior.

[Progress](../../PROGRESS.md) records completed checks and platform limits.
Native interactive, font/OpenGL raster, physical/audible and other-platform parity
remain unverified. Main bank menu, statements/transfers/loan management, interest,
arbitrary accounts/authentication, native world effects and allocation/GPU fault
injection remain unsupported or unverified.
