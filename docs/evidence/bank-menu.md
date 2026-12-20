# Account dial and bank management menu

The financial row dials the current account and opens the five-choice Manage
Existing Account menu. Account overview is a separate page.

## Native identity and recovered contract

Fresh read-only MCP calls identify project Uplink and exact open program
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base 0x08048000, analyzed and idle
with 6710 functions. Program options and disk identify SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Reads use saved revision `1792877132011:770c9b27:3`, unsaved false. Manager
status/instances respond; doctor retains its basename/qualified-program mismatch.
Exact MCP project/program metadata establishes the responding identity separately.
The ready GUI process holds database files under `/Users/alex/Uplink.rep`,
confirming the project at `/Users/alex/Uplink.gpr`. No native execution, annotations
or binary changes occurred.

| Qualified Linux anchor | Recovered behavior |
| --- | --- |
| FinanceInterface::ClickAccountButton 0x08068aa0 | Clicking the current account disconnects/resets the route, then dials bank address at 100,100 in mode 4 with account number as callback information. A different row selects that account instead; only one current account is modeled here. |
| PhoneDialler::DialNumber 0x0807d460 | Own separate copies of number and callback information before registration/creation. No expanded-map operation is made by these two entry functions. |
| FinanceInterface::AfterPhoneDialler 0x080687c0 | Disconnect/reset again, append/connect the retained bank, run the new location, look up the retained account number, read its Name/Security, SetSecurity and RunScreen 3. Missing bank/record/fields assert in native. |
| Person::CreateNewAccount 0x08164460 / BankComputer::CreateBankAccount 0x08109500 | Account creation passes security 3 and the accepted owner/password into the bank account. The menu's option threshold 10 therefore enables the current account's five options. General security/record state is not imported. |
| WorldGenerator::GeneratePublicBankServer 0x08157500 | Company name is the main title. Page 3 subtitle is Manage Existing Account. Choices are View Account, View Statement, Transfer money, Loans, Done, with next pages 12/11/7/10/0 and their recovered tooltips. Page 12 has View account subtitle and next page 3. |
| MenuScreenInterface::Create 0x080a4830 | Titles at 80,60,350,25 and 80,80,350,20. Five icon/text rows begin at -350,120 and -300,115 with 30-pixel spacing; targets 100,130 and 140,125. Durations are successive multiples of 1000/5, hence 200/400/600/800/1000 ms. Icons use the existing normal/highlight/click TIFFs. Security can disable native options. |
| ClickMenuScreenOption 0x080a5060 / DrawMenuOption 0x080a5170 | Icon and text release route to the declared next page. MenuText uses the text control's x and y+20, font 7. Captions are presentation, not routing identity. |
| RemoteInterface::RunNewLocation 0x080aed20 | Clears the old remote and resets Guest/security before creating the destination; native world/host restrictions can disconnect. The finance callback subsequently restores account authentication and page 3. Those world restrictions remain unmodeled. |

BankComputer::CreateBankAccount 0x08109300 writes both Record Name and Account
Number from the account-number field. BankAccount::SetSecurity 0x081080c0 stores
the security value subsequently written to that record. The remote Name is thus
an account identifier, not the human account owner. The supported grant's agent
name is an engine ownership check; it does not model that native record field.
Account overview must recover its display owner separately from BankAccount.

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

Selected `desktop.navigation` Lua chooses account dial, menu publication and
unsupported feedback through desktop-account-v1. C++ retains agent/bank/number,
distinguishes Map/Link/Account modes and validates the captured identity at dial
and completion. Editing the live route cannot retarget account completion.
Changing the account number or agent rejects authentication. Map/quick completion
hosts cannot consume an account callback.

The native RecordBank/Name/security model is not represented by SessionState.
Standalone instead grants transient access to this one modeled current account
only after a valid account completion and accepted menu publication. The grant
also requires the same live connected bank and identity. It is revoked by accepted
dial/reset/disconnect or remote replacement and is never reconstructed from a
persisted connected route. No credential or security setter is exposed to Lua.
This is a bounded source-model adapter, not native bank authentication simulation.

BankMenu borrows shared controls/dialogs, fonts/content and resources. It uses
PublicServerControls for scoped retirement, the existing RemoteTextPainter and
the same three cached CPU menu images as public pages. Its view paints remote
content without clearing the Desktop or dispatching shared input/overlays.
Reversible registration preparation retains the old remote and model on failure.
The new menu also retires through gateway/Links/disconnection replacement paths.
Bank-origin navigation messages retire with their page, including when a pending
account callback replaces it beneath the dialog. Desktop-owned errors remain
independent.

The transient `org.hackerelite.base:desktop.bank-menu` rule owns presentation IDs,
option order, five movement durations and action intents. C++ validates the
bounded row/action set, prepares typed title formatting with the selected bank's
SessionText owner and supplies geometry/rendering. Company heading is not a
second C++ English name. Fourteen contextualized English/en-xa keys map native
subtitle, five caption/tooltip pairs and the dynamic heading. The remaining two
keys are authored unavailable-page feedback, not recovered retail wording.

The default menu currently reports unavailable for all five destinations. View
Account will become the account overview in M11b3d3. No statement, transfer,
loan mutation, interest or bank main-menu success is fabricated. Ordinary bank
map/quick links remain unavailable, retaining their existing state/error contract.

Runtime v45/base 0.45.0 capture the four account hosts, bank menu behavior and
mode/binding changes. API 1, Lua/numeric patches, save fields, schemas and wire
formats stay fixed. Older gameplay identities reject read-only; catalog-only edits
remain compatible. [Pack API](../script-boundary.md#accepted-ownership)
and provenance define
the new extension contract independently of Ghidra's native evidence.

## Verification boundaries

[Authored bank checks](../../tests/bank.cpp) with
[custom packs](../../tests/bank.py) separate native/default geometry, movement,
connection/identity/local/map lifetime from replacement, suppression, feature/scope,
failed preparation/action and foreign-control rollback. A frame check verifies
that the bank heading survives the normal Desktop clear/draw pass. Profile bytes
and mtimes remain unchanged. [Frontend checks](../../tests/desktop.cpp) drive the
real financial row, dial completion, shared command consumption and bank handoff.

These checks are not native interactive, visual, font/OpenGL, audible, physical
device, numeric/RNG/save or other-platform parity. Missing/corrupt native world
records, arbitrary accounts, general security, host restriction/logging/trace/plot
side effects and allocation/GPU failure injection remain outside this slice.
