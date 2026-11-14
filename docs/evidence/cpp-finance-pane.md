# C++ Finance pane

L1d14 replaces desktop.finance with fixed C++ preparation and polling in
[FinancePane](../../src/ui/finance_pane.cpp). Its view, shared controls/dialogs
and Desktop account dial/navigation retain their mechanisms. The
[source comparison](../source-revisions/2026-11-08-cpp-finance-pane.json) records
eight read-only inputs; no source implementation was imported.

## Native reference

Read-only recovery on 2026-11-08 verified `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base 0x08048000, 6710 functions,
33 blocks, analyzed and idle. Imported and disk SHA-256 agree on
ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
Function reads retain saved revision 1792877132011:770c9b27:3, unsaved false.
Manager status/instances identify Ghidra 12.2, MCP 7.0.0 and PID 9614. Doctor
retains the basename/qualified-program mismatch; exact-path reads work.
No annotations, repairs or native execution were performed.

| Qualified anchor | Recovered contract |
| --- | --- |
| FinanceInterface::Create 0x08068430 | FINANCIAL title, empty total, AccNo/Bank/Balance headings, Logging on... account rows and current-account tooltip. Rows follow the native account list at y+100 with +20 spacing. Reset last poll to zero. |
| FinanceInterface::Update 0x08067af0 | Poll when last+5 is less than time(NULL), while visible. Reconcile account rows, look up each balance and sum the total. Read previous displayed balance, treating Logging on..., Failed to log on and -1 as no previous balance. Equal values suppress delta. |
| Update 0x08067c54 / 0x08067c56 / 0x08067c5c | CMP followed by signed JG/JL selects positive/negative formatting from current versus previous balance. |
| Update 0x08067fe2 / 0x080680a4 | Both branches use SUB EDX,EAX, passing a 32-bit result to the signed decimal formatter. The positive branch adds a literal plus before that result. |
| FinanceInterfaceTextDrawSplit 0x08068cf0 | Draw up to four ASCII space-separated tokens at x offsets 0/55/150/220, x+10/y+10, text width 256. |
| FinanceInterface::DrawAccountButton 0x08068e10 / DrawAccountsTitle 0x08068fe0 | Current-account gray gradient uses 0.4/0.6 and alpha 0.85; hover/press adds white border. Heading underline uses TitleText. |
| FinanceInterface::TitleClick 0x08069050 / LocalInterface::RunScreen 0x08079ad0 | Close to local-none, update HUD selection and request close.wav. Finance is local ID 9; only IDs 16/17 force expanded-map collapse. |
| FinanceInterface::ClickAccountButton 0x08068aa0 | Clicking a different account selects it. Clicking the current account captures bank/account, disconnects/resets and starts mode-4 dialling. |
| FinanceInterface::AfterPhoneDialler 0x080687c0 | Disconnect/reset, connect to the bank, read account Name/Security and open remote bank screen 3. Existing source-model dial adaptation remains separate from Finance presentation. |
| LocalInterfaceScreen::CreateHeight 0x0807a350 | Native local-panel dimensions. Prior finance evidence records truncating-conversion disassembly; this slice keeps the existing 1024x768 logical geometry. |

The Update disassembly confirms wrapping subtraction rather than relying on
undefined signed C++ overflow. INT_MIN to INT_MAX selects the positive pattern
with result -1, producing (+-1c); the reverse produces (1c). This is displayed
change, not a balance-changing economic rule. [Prior evidence](finance.md)
retains panel-conversion and raster details from the original migration.

## Standalone mapping and adapters

C++ prepares fixed base-qualified title, tooltips, headings/loading and typed
total/account/balance/delta patterns. All thirteen catalog IDs remain. Reference
English retains native columns and split loading tokens; translated loading is
one message. Frozen catalog selections preserve localization independently of
the retired behavior provider. Raw account number and bank address are never
recovered by parsing translated captions.

The supported source model contains exactly one current account, so its balance
is also the total. Native multiple-account reconciliation, failed bank lookup,
current-account switching and RecordBank/security simulation remain outside that
model. The previous displayed value is stored in C++ instead of parsed from the
row caption. No balance, loan or saved state changes during Finance polling.

Desktop calls update only at positive speed. Poll immediately once, then after
unsigned integral UI-second elapsed exceeds five. This preserves the source's
UI tick/wrap adapter; it does not reproduce native epoch-time behavior. Speed
does not scale polling time. Previous -1 or equality suppresses delta. Otherwise
signed comparison chooses the pattern; unsigned subtraction and bit_cast retain
the native 32-bit result without signed overflow.

Prepare every total/column before publishing the page and its two control
captions. Advance previous balance/deadline only with an accepted publication.
Initial label/tooltip/layout preparation precedes registration and local-pane
replacement. Failure preserves accepted text/control identities, discards pending
intent and reports once. Later polls/actions stop. Cancellation and teardown
remove only owned controls/dialogs, preserving reused names and foreign modals.

Close/Account publish typed intents to the existing Desktop consumer. That owner
keeps checked account dial, local/map/remote handoff and close audio. Closing
Finance preserves a sibling dial; map expansion retires Finance after preparation.
No direct authentication, transaction, interest charge or save is added.
Dense-column language fit, legacy metrics and RGBA8 alpha 217 remain existing
rendering limits rather than native OpenGL pixel parity.

Retired: desktop.finance, scripts/desktop_finance.lua, desktop-finance-v1,
three exports and five hosts: present, balance, update, request and show_message.
The shared desktop-local-v1 navigation API remains. Base 0.88.0/runtime v88 leave
eleven providers: four game rules/data, five pending C++ controllers/services and
two mixed cases. v87 records reject unchanged without a converter; no saved
field, schema, wire or provider state changes. Catalog-only contributions retain
current gameplay identity. Economic rules and recurring gameplay acceptance stay
separate.

## Verification boundary

[Finance contracts](../../tests/finance.cpp) retain native geometry, first/strict
polling, equality/-1 suppression, signed 32-bit edge cases, UI wrap, pause/resume,
en-xa, account dial, close audio and independent pane/map/remote lifetimes.
Real label/tooltip/column/delta preparation failures replace obsolete VM cases.
They check that neither a partial total/row nor a late account intent publishes.
Registration loss checks error-once behavior, scoped failure dialogs and foreign
control survival. Cancellation and shared-modal ownership retain focused checks.

Frozen combining translations check title/total formatting, unchanged raw row
values and gameplay identity, and Close through translated labels. Legitimate
remaining Desktop navigation suppression/errors retain separate checks.
[The driver](../../tests/finance.py) also checks app startup/close and retired
feature/target rejection while preserving disposable profiles/preferences.
[historical slice log](../STATUS.md#historical-checks) records actual build, renderer, installed-content,
compatibility and static results. Synthetic checks do not establish native
interactive/full-retail, all-font/resolution/GL, physical input/IME, audible or
whole-language parity. Linux/GCC, Windows/MSVC and hosted CI need separate runs.
