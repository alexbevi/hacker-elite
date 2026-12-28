# Account dial and bank management menu

The financial row dials the current account and opens the five-choice Manage
Existing Account menu. Account overview is a separate page.

## Native identity and recovered contract

Read-only Ghidra queries used the [Linux x86 reference](../../UPLINK-ARCHITECTURE.md#binary-and-resource-identities)
at saved revision `1792877132011:770c9b27:3` with no unsaved changes.
The local executable matched the recorded hash.
The native program was not run.

| Qualified Linux anchor | Recovered behavior |
| --- | --- |
| FinanceInterface::ClickAccountButton 0x08068aa0 | Clicking the current account disconnects/resets the route, then dials bank address at 100,100 in mode 4 with account number as callback information. A different row selects that account instead. |
| PhoneDialler::DialNumber 0x0807d460 | Own separate copies of number and callback information before registration/creation. No expanded-map operation is made by these two entry functions. |
| FinanceInterface::AfterPhoneDialler 0x080687c0 | Disconnect/reset again, append/connect the retained bank, run the new location, look up the retained account number, read its Name/Security, SetSecurity and RunScreen 3. Missing bank/record/fields assert in native. |
| Person::CreateNewAccount 0x08164460 / BankComputer::CreateBankAccount 0x08109500 | Account creation passes security 3 and the accepted owner/password into the bank account. The menu's option threshold 10 therefore enables the current account's five options. |
| WorldGenerator::GeneratePublicBankServer 0x08157500 | Company name is the main title. Page 3 subtitle is Manage Existing Account. Choices are View Account, View Statement, Transfer money, Loans, Done, with next pages 12/11/7/10/0 and their recovered tooltips. Page 12 has View account subtitle and next page 3. |
| MenuScreenInterface::Create 0x080a4830 | Titles at 80,60,350,25 and 80,80,350,20. Five icon/text rows begin at -350,120 and -300,115 with 30-pixel spacing; targets 100,130 and 140,125. Durations are successive multiples of 1000/5, hence 200/400/600/800/1000 ms. Icons use the existing normal/highlight/click TIFFs. Security can disable native options. |
| ClickMenuScreenOption 0x080a5060 / DrawMenuOption 0x080a5170 | Icon and text release route to the declared next page. MenuText uses the text control's x and y+20, font 7. Captions are presentation, not routing identity. |
| RemoteInterface::RunNewLocation 0x080aed20 | Clears the old remote and resets Guest/security before creating the destination; native world/host restrictions can disconnect. The finance callback subsequently restores account authentication and page 3. |

BankComputer::CreateBankAccount 0x08109300 writes both Record Name and Account
Number from the account-number field. BankAccount::SetSecurity 0x081080c0 stores
the security value subsequently written to that record. New records use an
account identifier as the login Name. The [record browser](bank-records.md#name-rewrite-and-standalone-prerequisites)
can change that Name. The dial also checks the active agent. Account overview
gets the display owner separately from BankAccount.

The source Desktop retains the expanded map during account dial, unlike its
map-connect entry. It collapses it on remote replacement. Standalone keeps this
source lifetime, refreshes the visible map's disconnected feedback before accepted
dial publication, and collapses only after successful bank-page preparation.
[Map handoff](map-handoff.md) documents the existing remote/mode boundary. Local
finance remains independent throughout; closing it cannot retire its pending dial.

## Withdrawal and transfers

The Linux x86 stock menu constructor at `0x08157500` exposes account
overview, statement, transfer, loans and return. It has no withdrawal
action. `BankAccount::TransferMoney` at `0x08108360` debits a resolved
source account and credits a resolved destination account.
`Person::GetBalance` at `0x081642c0` totals bank-account balances.
The [Loans page](bank-loan-terms.md#native-loan-management) adjusts an
account's balance and debt together. The inspection used exact program
`/Linux/uplink.bin.x86`, the SHA-256 above, and Ghidra revision
`1792877132011:0c9fe5fc:15`. It identifies no separate withdrawal or
wallet path in the checked bank flow.

## Standalone mapping

[Desktop](../../src/app/desktop.cpp) retains the agent, bank and account number
during Finance dialling. Editing the live route cannot retarget completion.
Changing the number or agent invalidates the attempt. Map and quick-link
dialling cannot use the account callback. The
[customer contract](../content/authentication.md#customer-bank-pages) covers
canonical credentials, the legacy current-account path and grant lifetime.

The [menu](../../packs/hacker-elite/src/ui/screens/bank_menu.lua) formats the
bank heading and chooses the five rows, tooltips and actions. The
[shared widget](../../packs/hacker-elite/src/ui/widgets/menu.lua) reproduces
the icon states and motion above. The [Desktop form host](../../src/app/desktop.cpp)
checks commands and prepares replacement controls before retiring the old
page. Dialogs created by the menu retire with it. Desktop-owned dialogs
remain independent.

## Verification boundaries

[Bank checks](../../tests/bank.cpp) cover geometry, movement, connection,
identity, map lifetime and foreign-control rollback. They use
[custom packs](../../tests/bank.py) for catalog overrides and failed preparation.
A frame check verifies that the heading survives the Desktop clear/draw pass.
[Customer checks](../../tests/lua/scenarios/bank_menu.lua) exercise replacement during
motion, denial, rollback and statement return. [Frontend checks](../../tests/desktop.cpp) drive the
real financial row, dial completion, shared command consumption and bank handoff.

These checks are not native interactive, visual, font/OpenGL, audible, physical
device, numeric/RNG/save or other-platform parity. Missing/corrupt native world
records, arbitrary accounts, general security, host restriction/logging/trace/plot
side effects and allocation/GPU failure injection remain outside this slice.
