# Bank loan terms and C++ account view

L2a replaces the mixed desktop.bank-account provider with selected
bank.loan-terms and a fixed C++ BankAccountPage. The rule is game-owned through
BankLoanTerms/GameSession, usable without a page. No interest charge is added.
[Two source paths](../source-revisions/2026-11-09-bank-loan-terms.json) were compared
read-only; no new ScummVM implementation was copied. Existing notices remain.

## Native reference

Read-only checks on 2026-11-09 verify /Users/alex/Uplink.gpr, exact program
/Linux/uplink.bin.x86, x86:LE:32:default/gcc, base 0x08048000, analyzed/idle and
6,710 functions. Imported/disk SHA-256 agree on
ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
Saved revision remains 1792877132011:770c9b27:3, unsaved false. Manager
status/instances identify Ghidra 12.2, MCP 7.0.0 and ready PID 9614; doctor retains
its known basename/qualified-program mismatch. Exact MCP project/metadata/options/
analysis/decompilation/disassembly reads work. No Ghidra mutation/native execution.

| Qualified Linux anchor | Recovered contract |
| --- | --- |
| AccountScreenInterface::Create 0x0808a4a0 | Resolve the authenticated account; fixed title/subtitle, four heading/value pairs, APR and OK. Owner and signed decimal number replace placeholders immediately. Reset last poll and call Update before returning. |
| AccountScreenInterface::Update 0x0808a0a0 | Read balance/loan without mutation; set decimal captions and (%d%% apr). Poll only when last time +5 is strictly less than current time; resample time after the poll. |
| Update 0x0808a0bd/0x0808a0bf | CMP current time against last+5, signed JLE skips the refresh at equality. |
| Update 0x0808a170..0x0808a18b | Signed CMP/JLE at 3000 and 7000, then CMP/JG at 10000. Inclusive tiers return 20%, 40%, 70%; larger loans return 100%. |
| CloseClick 0x0808ab00 / EscapeKeyPressed 0x0808ab70 | Follow configured next page unless -1; Escape calls CloseClick. |

[Earlier evidence](bank-account.md) records owner/account-number identity, exact
geometry, generated page-12 to page-3 mapping and current-account grant. This
slice preserves those contracts. It retains the source immediate-first-poll
adapter and unsigned whole-second UI milliseconds, including millisecond wrap.
It does not reproduce native signed epoch overflow or wall-clock adjustment.
Desktop still gates later updates/input on positive speed. General account
records/security and missing-account fallback are not invented here.

## Game rule and view boundary

[Default Lua](../../packs/org.hackerelite.base/scripts/bank_loan_terms.lua) owns only
the recovered loan-rate thresholds. Target org.hackerelite.base:bank.loan-terms
requires bank-loan-terms-v1 and declares null state_schema with exactly
annual_rate(integer) -> integer. No hosts, catalogs, clock or RNG are exposed.
Input principal and output whole percentage must be nonnegative int32; no implicit
float coercion or division. Custom rates may exceed 100 within that integer
range; UI text preparation must still succeed. That extension bound is a new API
choice, not native arithmetic recovery. Stateful terms are outside this contract;
VM locals are not persisted. Future interest transactions require their own
schedule, arithmetic, state and native recovery.

[BankLoanTerms](../../src/game/bank_loan_terms.cpp) activates selected base/custom
providers through ContentSet::activate. SessionOpening prepares one owner for
created/restored sessions before storage/publication. GameSession receives it only
after checked publish. Session completion/save preserves the owner; reset/logoff
retires it. GameSession::bankLoanRate exposes it independently of a view.
Execution/result/budget/cancellation failures latch the rule without fallback;
invalid caller principal rejects before execution without poisoning the owner.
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

Base 0.94.0/runtime v94 retire desktop.bank-account, bank_account.lua, three UI
exports, seven hosts and desktop-bank-account-v1. The new terms feature/export
replace the economic part only. Six providers remain: five game rules/data and
one mixed Links controller. API 1, catalogs, saved fields/schema/wire formats stay
fixed. v93 sessions reject unchanged without conversion; translations preserve
gameplay identity. [The pack contract](../CONTENT_PACKS.md#l2a-bank-loan-terms-and-c-account-view)
records the full API. Existing bank provenance retains the retired record;
[terms provenance](../../packs/org.hackerelite.base/provenance/bank-loan-terms.json)
maps the new rule. The [custom fixture](../../tests/fixtures/rule-packs/org.example.loan-terms/manifest.json)
uses 17% through 3000, deliberately differing from native.

## Checks and limits

[Rule/account checks](../../tests/bank_account.cpp) verify exact default boundary
values, invalid caller input, the actual custom example without a view, result/
feature/signature/schema/host/budget/module errors, cancellation and latched
failure. Translation-only selection preserves gameplay identity. GameSession
supplies custom terms before page creation and after page cancellation. A failed
replacement preparation preserves live state and selected terms. The same
C++ page displays them. Translation resolution, actual text/tooltip preparation
failures, foreign registrations and first/later rule errors retain rollback and
scoped lifetime. [Bank flow](../../tests/bank.cpp) retains dial/menu/overview,
OK/Escape/dialog guards, immediate/strict/paused polls, all APR boundaries and
English/en-xa painting. Public fixtures contain no retail assets.

PROGRESS.md records exact build/install, focused regression, save rejection and
observed platform checks. Synthetic rules/UI checks do not prove native world
simulation, interest accrual, native save import, persistent recurring custom
rules, physical input/IME, listening or cross-platform parity. L3 and the tutorial
remain separate work; this stateless rate query does not satisfy their gates.
