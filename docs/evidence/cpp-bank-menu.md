# C++ bank menu

L1d15 moves the fixed management menu into [BankMenu](../../src/ui/bank_menu.cpp).
The [eight-path source comparison](../source-revisions/2026-11-09-cpp-bank-menu.json)
records the read-only ScummVM inputs. No new implementation was imported; the
adapted owner's notice remains. Loan terms stay with the separate bank-account
provider and account dial/navigation stays with Desktop.

## Native reference

Read-only Ghidra recovery on 2026-11-09 verifies project `/Users/alex/Uplink.gpr`
and exact program `/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, image base
0x08048000. Imported and disk SHA-256 agree on
ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
The program is analyzed; function reads retain saved revision
1792877132011:770c9b27:3 with unsaved changes false. No Ghidra mutations or native
execution occurred. [Prior account evidence](bank-menu.md) retains the separate
authentication/source-model adaptation.

| Qualified Linux anchor | Recovered contract |
| --- | --- |
| WorldGenerator::GeneratePublicBankServer 0x08157500 | Page 3 uses company title and Manage Existing Account subtitle. View Account, View Statement, Transfer money, Loans, Done target pages 12/11/7/10/0, each with security threshold 10. |
| MenuScreenInterface::Create 0x080a4830 | Titles at 80,60,350,25 and 80,80,350,20. Rows start at icon -350,120+30i and text -300,115+30i; movement targets 100,130+30i and 140,125+30i. Five rows have durations 200/400/600/800/1000 ms. Enabled rows register normal/highlight/click TIFFs and release callbacks. Security above the threshold takes the dimmed/no-callback branch. |
| MenuScreenInterface::ClickMenuScreenOption 0x080a5060 | Parse internal row/page/host identity, then RunScreen for a nonnegative target. Icon and text share the callback; caption text is not identity. |
| MenuScreenInterface::DrawMenuOption 0x080a5170 | Draw MenuText at the text control's x and y+20 using font 7. |

The supported current-account grant represents native security 3, so all five
choices are enabled. This slice does not add general security, arbitrary accounts
or bank page generation. Existing float movement rates, integral UI timestamps,
truncating positions, final target snap and unsigned half-range/backward-clock
guards remain source adapters rather than a native wall-clock parity claim.

## Standalone ownership and failure boundaries

C++ prepares the heading with a named bank argument and the producer's SessionText
company owner. It resolves the subtitle and five label/tooltip pairs from frozen
base-qualified catalogs. Fourteen catalog IDs remain, including the separate
unavailable feedback. No display wording moves into C++ literals or changes
button/action identity.

The complete page, glyphs, tooltips and three images prepare before reversible
registration. Failure preserves the old remote, connection candidate and foreign
controls. Fixed release callbacks use weak ownership. Shared modals and a pending
request block another action. A missing/replaced owned registration stops
movement, clears requests and reports failure once. Cancellation removes only
owned controls/dialogs, leaving replacement controls and foreign modals intact.

Desktop retains captured agent/bank/account checks, connection mode, remote/map
handoff and unavailable-page feedback. View Account opens the existing overview;
statement, transfer, loans and Done remain explicitly unavailable. The selected
bank-account provider still supplies overview policy pending L2a's separate
loan-terms/view split. No charge, interest, transfer or persistent field changes.

Retire desktop.bank-menu, scripts/bank_menu.lua, desktop-bank-menu-v1, two exports
and four hosts under base 0.89.0/runtime v89. API 1 and saved fields/schema/wire
formats stay fixed. v88 gameplay identities reject unchanged without conversion.
Catalog-only translation preserves the resolved gameplay identity. Retired
feature/target requests reject at content admission before writes or startup.
No replacement UI host or behavior is introduced.

## Verification boundary

[Bank contracts](../../tests/bank.cpp) and [fixtures/app checks](../../tests/bank.py)
cover default geometry and intermediate/final movement across clock wrap,
backward-clock rejection, icon/text routing, pending/modal blocking, lost
registrations, foreign-control/dialog cancellation, translations with equal
gameplay digest, invalid title/label/tooltip rollback and retired API rejection.
Existing Desktop checks retain account capture, stale identity, independent local
pane, expanded-map lifetime, drawn heading and account-overview handoff. Every
read-only flow preserves profile/session bytes and mtimes. Installed checks use
the installed catalogs, ICU and application; no retail assets are required.

[historical slice log](../STATUS.md#historical-checks) records exact commands and observed platforms. These checks do not
prove native interactive, font/OpenGL, audible, physical-input or other-platform
parity. General RecordBank/security simulation, additional accounts, bank
transactions and allocation/GPU failure injection remain outside this slice.
