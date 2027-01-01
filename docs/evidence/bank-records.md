# Bank administration records

## Reference and scope

Read-only Ghidra inspection on 2026-11-19 used the verified Uplink project at
`/Users/alex/Uplink.gpr`, exact program `/Linux/uplink.bin.x86`,
`x86:LE:32:default`/gcc, base `0x08048000`, SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Function responses retained revision `1792877132011:770c9b27:4`, unsaved false.
No database changes or native execution occurred. The bank-only standalone View
All Accounts path uses these findings. It is separate from customer
Account/Statement and host Logs. [Company Internal Services](#company-record-screen)
uses the same native screen. The [current contract](../content/records.md#bank-administration-records)
owns the authoring API and C++ publication boundary.

| Qualified native function | Address | Responsibility |
| --- | --- | --- |
| WorldGenerator::GeneratePublicBankServer | `0x08157500` | Admin menu 16 opens generic screen 17 with type 11, title from the bank, subtitle Bank accounts and return page 16. Host Logs remains page 18. |
| RecordScreenInterface::ScreenID / Create | `0x080aca20`, `0x080ad360` | Screen ID 11; create titles, first record, navigation and Commit/Close controls, then append a computer access log. |
| RecordScreenInterface::CreateRecord | `0x080acb20` | Display one inherited RecordBank ordinal, including the special bank-owner projection for Name. |
| RecordScreenInterface::ScrollLeftClick / ScrollRightClick | `0x080ad340`, `0x080ad2a0` | Previous/next ordinal; no wrap or extra access-log write. |
| RecordScreenInterface::CommitClick | `0x080ad750` | Proxy gate, copy displayed fields back to the record and append Changed Record evidence. |
| RecordScreenInterface::Update / CloseClick / Remove | `0x080aca10`, `0x080adae0`, `0x080ad190` | No polling; configured Close return; remove registered fields and controls. |
| RecordBank::GetRecord(int) | `0x0811c3c0` | Resolve the list ordinal, returning null outside the list. |
| BankAccount::GetAccount(char*, char*) | `0x08108230` | Resolve the exact bank and raw account-number string through its account tree; no numeric-prefix conversion. |
| BankComputer::CreateBankAccount(BankAccount*) | `0x08109300` | Create Name/Password/Security/Account Number fields and insert the record sorted by Name. |
| Record::ChangeField(char*, char*) | `0x0811cc20` | Replace the stored field value, or add a missing field; no bank-account owner/balance mutation. |
| UserIDScreenInterface::ProceedClick / RecordBank::GetRecordFromNamePassword | `0x080b75b0`, `0x0811d7c0` | Authenticate by the joint Name/Password query and retain the entered name as the remote principal. |
| AccountScreenInterface::Create / RecordBank::GetRecord(char*) | `0x0808a4a0`, `0x0811d590` | Resolve the first Name-only match, then its Account Number; duplicate query matches return the first record. |
| BankComputer::Save / Load | `0x08108f80`, `0x08108ff0` | Delegate base Computer storage and save/load the separate account tree; these wrappers do not call CreateBankAccount. |
| Computer::ChangeSecurityCodes | `0x0810ac40` | TYPE 8 takes the no-password-change path, returns false and still enables every nonnull system. |
| MissionGenerator::Generate_TraceUser_MoneyTransfer | `0x081363e0` | Read the source BankAccount password and number directly; create a numeric account grant independently of the record Name. |
| BTree<char*>::PutData / RecursiveConvertIndexToDArray / RecursiveConvertToDArray | `0x0805a090`, `0x080599e0`, `0x08059ab0` | Unbalanced string-key insertion and matching key/value preorder: current node, left subtree, right subtree. |
| button_click / EclClickButton / EclMakeButtonEditable | `0x08053840`, `0x08178030`, `0x08178130` | Ordinary click state/audio is separate from editable-button registration. |
| keyboard | `0x08050e80` | Ordinary text input requires EclIsButtonEditable on the highlighted button. |
| textbutton_draw / clear_draw / text_draw | `0x080554b0`, `0x08052ae0`, `0x08054f10` | Scissor each cell, clear solid Background, wrap at the field width, draw at x+10/y+10 in 15-pixel steps, and add TextBorder only on hover/press. Editable cursor handling is separate. |

## Browse and publication

The admin menu's View All Accounts option requires security at most 10 and routes
to RecordScreenInterface. It does not enumerate BankComputer's financial-account
tree. Create starts at ordinal zero in the computer's inherited RecordBank.
Prev stops at zero; Next changes ordinal only when the next record exists.
Record IDs and numeric account numbers are not these navigation positions.
A missing record produces no field controls. A Proxy-allowed Commit then asserts
that the record exists; the standalone operation must reject this case before
publishing changes or evidence.

Titles use 80,60,350,25 and 80,80,350,20. Fields begin at y=150, with labels at
x=20,width=120 and values at x=140,width=300. Height is 15 times one plus the
newline count in the original stored value; the next row follows after another
five pixels. Keys and values use matching field-tree preorder. Native account
creation adds Name, Password, Security and Account Number in that order. Together
with the unbalanced tree traversal, this derives the default display order Name,
Account Number, Password, Security. It is not alphabetical map iteration.
The ordinary text-button drawing path clears a solid cell, wraps its caption and
clips the result to the original bounds. It does not allocate or draw a gradient
background for each value. Passive titles have no hover/press border.

For the exact key Name, CreateRecord searches the same record for Account Number,
then resolves BankAccount using the connected bank and that raw number. If found,
the displayed Name value is BankAccount's owner string. Missing fields or an
unresolved account leave the original record value displayed. Raw bytes at
`0x0819a74a` confirm the key comparison is `Name\0`.

The values are ordinary text buttons with click/highlight callbacks. Neither
Create nor CreateRecord registers them with EclMakeButtonEditable. button_click
only changes clicked state and requests mouseclick.wav. keyboard checks the
separate editable list before passing text to textbutton_keypress. This path
therefore does not establish keyboard editing of the displayed fields.

Prev is 20,370,50,20; Next is 75,370,50,20; Commit is 230,370,80,20; Close is
320,370,80,20. Controls use recordscreen_scrollleft, recordscreen_scrollright,
recordscreen_commit and recordscreen_click with the configured return page/bank.
Close returns to admin page 16. Update is empty, so displayed values do not poll
for live financial changes. CreateRecord removes/recreates the current field
controls; Remove calls it with -1 to retire them.

After creating the page, Create appends one type-1 computer log with date now,
source Connection::GetGhost, owner PLAYER, suspicion zero and data1 Accessed logs.
Browsing does not append another entry. Commit first checks IsRunning_Proxy and
shows Error / Denied access by Proxy Server on denial, before resolving or
changing the record. An allowed Commit walks the paired title/value controls,
calls ChangeField with their displayed key/value strings, then appends a type-1
computer log with the same source/owner/flag and data1 Changed Record #N, where N
is the current ordinal. Neither path writes the account's financial log bank or
changes its owner, balance, loan, principal or security grant.

## Name rewrite and standalone prerequisites

CreateBankAccount initially writes both Record Name and Account Number from the
numeric account number. CreateRecord can substitute the human owner only in the
display. Commit copies that substituted value back into Record Name. Static
control flow therefore establishes a permitted bank Commit that changes Name
even without keyboard edits. It does not update Account Number or BankAccount's
owner. Subsequent native login behavior after this rewrite was not executed here,
but its lookup contracts are established separately. ProceedClick queries both
Name and Password together, then retains the entered name and matched security.
AccountScreen::Create resolves that name without the password and uses the
resulting record's Account Number to find the financial account. GetRecord warns
on multiple matches and returns the first in bank order. If several records
acquire the same owner name, the credential match and later account resolution
can therefore select different records. Do not add uniqueness or a remembered
record-ID lookup to the default policy without identifying that adaptation.

The standalone model now retains that distinction:

- [SessionFinancialWorld::validate](../../src/game/session_financial.cpp) requires a unique Account Number mapping
  between password records and financial entries, independently of Name.
- [SessionComputer::accounts](../../src/game/session_state.cpp) permits duplicate credential Names only on TYPE 8.
  The [default authentication helper](../../packs/hacker-elite/src/game/security/world_authentication.lua)
  scans for the first joint Name/Password match; credential discovery retains
  first-Name lookup. Its 1,024-host-call budget covers all 256 credential rows.
- [GameSession::readRemoteBankAccount](../../src/game/game_session.cpp) normalizes the principal's semicolons,
  finds the first Name match, then resolves that row's numeric Account Number.
  It does not retain the accepted password row or equate the two fields.
  Bank authority now compares the full ordered record bank so external reference
  changes cannot retarget a retained customer grant.
- [Security reset capture](../../src/game/security_reset.cpp) permits duplicate TYPE-8 Names while retaining
  unique record IDs. A fresh read of ChangeSecurityCodes at the same revision
  confirms that this path enables bank systems without looking up or rotating
  bank credentials. [Reset checks](../../tests/security_reset.cpp) retain that
  no-password/no-RNG result and reject duplicate IDs or ordinary duplicate Names.
- [Money-transfer investigation preparation](../../src/game/mission_generation.cpp)
  resolves the source password by its unique password-bearing Account Number
  record, skipping noncredential rows. The native factory still uses the numeric
  username after Name changes. [The factory evidence](account-change-missions.md#selected-money-transfer-factory)
  records that behavior; the standalone does not invent an owner-name grant.

The existing wire fields preserve both keys and record order. Body 58 and base
0.1.0 remain. Runtime v264 records the bank Commit permission target and the two
selected access-log events/text hosts; no transient page state is serialized.
[Authentication checks](../../tests/world_authentication.cpp) cover duplicate
password selection, first-Name credentials, case, sanitization, ordinary-name
uniqueness and full-capacity queries. [Account checks](../../tests/financial_access.cpp)
distinguish the accepted password row from the displayed account and restore it
under default/denying providers. [Codec checks](../../tests/session_record.cpp)
preserve renamed duplicates and reject duplicate/orphan numeric mappings.
[Customer UI checks](../../tests/financial_customer.py) exercise stored owner-name
login, Password Breaker, account/statement pages and a fresh-process continuation.
[Bank administration checks](../../tests/bank_administration.py) now open the live
record page after parent completion, browse inherited order, publish actual
Name rewrites/logs, retain duplicates and restore the captured accepted/denied
worlds in another process. Default Proxy refusal and custom permission through
Proxy are checked separately from custom denial. Failed entry rendering, late
entry/Commit writers, empty Commit, cancellation and stale publication preserve
the accepted world. Prepared worlds agree with diagnostics disabled/enabled.

[RecordFields](../../src/game/record_bank.h) retains no historical field-tree
insertion order. The [Lua browser](../../packs/hacker-elite/src/ui/screens/host_records.lua)
therefore displays existing Name, Account Number,
Password and Security fields first, then extra keys in map order. This matches
default bank creation without inventing saved tree history. It preserves stored
record order, IDs, unknown fields and raw financial facts. Known labels use
catalogs independently of protocol keys, as required by the standalone boundary.

The [shared record view](../content/records.md#record-browser-view) maps
the native controls to read-only cells and checked commands. Selected rules
own commit permission and access-log production. The bank-administration scope
protects read and commit operations, including against a numerically permitted
customer principal. Both semantic events use the existing access-log owner. Candidate
record changes, logs and updated authentication facts publish together after
view/authority/world guards through GameSession::commitHostRecords. No record
values, passwords or owner text belong in debug diagnostics.

The page has no polling update or saved UI state. Multiline raw height, no-op
repeated Commit evidence, customer-scope rejection and retired callback behavior
are covered by the same synthetic checks. They do not establish native execution,
physical input, audible output or complete retail raster parity.

The RecordScreen vtable at `0x081a02c8`, recovered through its destructor at
`0x080adbd0`, resolves offsets +0x3c/+0x40 to the base Return/Escape handlers at
`0x080af280`/`0x080af290`. Both return zero. This screen does not inherit
AccountScreen's Escape-to-Close behavior.

## Company record screen

Read-only inspection on 2026-11-21 used the exact Linux reference program above,
saved revision `1792877132011:57ded7a6:3`. No native execution occurred.
`WorldGenerator::GenerateInternalServicesMachine` at `0x08159230` creates
menu row 1 at security 10, generic type-11 page 4 with company and Records
headings, and next page 1. The constructor inserts a canonical record with Name
admin, the generated Password, and Security 1.

`RecordScreenInterface::Create` (`0x080ad360`) opens ordinal zero and logs
Accessed logs after constructing the controls. CreateRecord (`0x080acb20`)
uses the connected computer's inherited RecordBank and registers value cells
with press/hover callbacks and no release action or input registration.
The Name projection depends on resolving an Account Number in a bank. The
generated company record displays its original Name and other stored values.
Native Prev/Next stop at the ends. Commit (`0x080ad750`) checks for a running
Proxy, copies the displayed fields, and logs Changed Record # with the
zero-based ordinal. Close (`0x080adae0`) returns to the host's captured next page.
[The current company contract](../content/records.md#company-host-records)
maps the shared controller, bank and Lua targets.
