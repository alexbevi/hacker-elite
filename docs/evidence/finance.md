# Financial local pane

C++ owns Finance framing, polling, row selection and navigation. Catalogs own
display text; selected Player financial policy supplies the total balance.

Finance owns the current-account rows, polling, selection and close.
Account dialling and bank pages are separate Desktop operations.

## Native identity and observations

Read-only Ghidra calls verified project `/Users/alex/Uplink.gpr`, program
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, image base 0x08048000, analyzed and
idle with 6710 functions. Imported SHA-256 is
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Saved revision was `1792877132011:770c9b27:4`, with no unsaved changes. Manager
status/instances found the ready endpoint; doctor reported the known basename
versus qualified-program mismatch. MCP identity/analysis metadata verified the
exact responding program independently. No native execution or annotations occurred.

| Native anchor | Recovered contract |
| --- | --- |
| FinanceInterface::Create 0x08068430 | Ordinary local panel/title; empty total, AccNo/Bank/Balance headings, initial Logging on... row and account tooltip. Account rows start at panel y+100, advancing 20 pixels. |
| LocalInterfaceScreen::CreateHeight 0x0807a350 | Width truncates logical width times stored double 0.29. x=width-panelWidth-3; y truncates the untruncated product divided by 188, times 100, plus 30. Height truncates 300 times float height/480. At 1024x768 the panel is 725,187,296,480. Disassembly confirms x87 truncating conversion. |
| FinanceInterface::Update 0x08067af0 | time(NULL), update only when lastPoll+5 < now; initially populated on first update. Read account balance, compare to prior displayed value, suppress delta for previous -1 or equality, otherwise retain one poll's change. Total is the sum of account balances. |
| Update subtraction 0x08067fe2 / 0x080680a4 | Signed comparison selects positive/negative pattern; subtraction itself is 32 bits before %d formatting. INT_MIN to INT_MAX produces (+-1c); reverse produces (1c). |
| FinanceInterfaceTextDrawSplit 0x08068cf0 | Up to four whitespace-separated tokens; column offsets 0,55,150,220; x+10/y+10 baseline, text_draw width 256. |
| DrawAccountButton 0x08068e10 / DrawAccountsTitle 0x08068fe0 | Selected current account has gray 0.4/0.6 gradient with float alpha 0.85; white hover border. Other rows call clear_draw 0x08052ae0, which fills the theme Background color. Heading underline uses title color. |
| FinanceInterface::TitleClick 0x08069050 / LocalInterface::RunScreen 0x08079ad0 | Close selects local None, clears HUD selection and requests close.wav. Finance is local screen 9; only local IDs 16/17 force expanded-map collapse. |
| ClickAccountButton 0x08068aa0 / AfterPhoneDialler 0x080687c0 | Account mode retains bank address/account number, disconnects/resets before dial, resets again after it, resolves that Account Number to Name/Security and opens bank screen 3. Clicking a different row only changes the current index. The callback retains its original bank/key even if selection changes during dialing. |
| RemoteInterface::SetSecurity 0x080aec60 | Copies a name shorter than 128 bytes, terminates it and stores the security integer. It emits no Login event. Customer reads subsequently use the first Name match, independently of the retained Account Number. |

The read-only Desktop/local/map source comparison supplies local-before-remote
positive-speed updates, independent local/remote lifetimes and closing local
before map expansion. Earlier [toolbar](hud-toolbar.md) and
[map handoff](map-handoff.md) evidence establish those entry/mode contracts.

## Standalone mapping and deliberate differences

`FinancePane` borrows Desktop's session, content, fonts, button manager and shared
dialogs. `FinancePaneView` paints only that panel. Desktop owns one pane lifetime,
its toolbar selection and reversible registrations. It services shared input and
overlays once, updates finance before remote at positive speed, and keeps finance
across remote replacement and pending dial completion. Map expansion retires the
pane only after successful preparation; opening finance leaves expanded mode intact.
The existing shared close cue is not duplicated during map expansion.

Finance captures the saved Player references in order, with one row per account
and 20-pixel spacing. Each row has its own previous displayed balance and native
signed comparison/wrapped subtraction. Known references resolve to the actual
current or additional Player owner. Older unknown financial histories retain the
single current-account view. Typed captions never supply state or credentials.
The total uses selected `world.player-financial` balance policy for a known list;
its default preserves native 32-bit summation. No UX Lua provider is activated.

Clicking a noncurrent row emits its captured reference. Desktop prepares a C++
owner promotion/demotion and replacement security descriptions, preflights Finance,
then publishes only account ownership and the security-bank binding. Connection,
trace progress, authentication grants, tasks, records, clocks, RNG and Player list
order are retained. An older prepared security command becomes stale. Failure
before commit retains the accepted account and view; no default rule replaces a
failed custom security description.

Clicking the current row follows the existing account dial. The retained bank/key
is checked against Player ownership, not against later current selection.
`GameSession::prepareBankConnection` composes connection admission, the canonical
record's Name/Security and selected customer permissions before publication.
It publishes the connection and customer grant together, without a password
query, Login event or bank-administration proof. A custom permission error
publishes neither; permission denial remains denial. Denied connection admission
uses the existing offline/private failure screen and disconnected route, without
bank controls or a customer grant. No default provider replaces it.
Customer reads resolve the first matching Name, so duplicate owner names projected
by the bank Records view retain their native behavior. Account pages capture that
resolved reference and the principal/epoch guards across later Finance selection.
Only unknown legacy financial histories retain the existing overview adapter.
The [authentication contract](../content/authentication.md#customer-bank-pages)
owns the grant and customer-page rules.

Native epoch seconds are replaced by the existing source UI tick adapter:
first advance polls immediately, later polls require more than five integral
seconds, with unsigned-wrap handling. Game speed gates calls but does not scale
this clock. No system clock, account mutation or immediate save is added.

Base English keeps legacy columns and splits Logging on... as native words.
Translated/custom loading stays one complete message. Headings and account
fields use separate typed catalogs, without splitting translated whitespace.
New text uses the existing font cascade/ICU layout. The fixed dense columns are
not a claim of arbitrary-language fit. The source's RGBA8 alpha 217 adapts native
float 0.85; SDL pixel/blending behavior does not establish exact native OpenGL raster parity.

The [ownership contract](../script-boundary.md#accepted-ownership) keeps the
controller in C++. All 13 catalog IDs retain translator context and native source
mapping. Title/headings/tooltips/loading map to Create; typed total and per-row
number/bank/balance/delta map to Update. Resource paths, account/control identities
and action IDs remain independent of localization. Rows retain native fixed
geometry without adding scrolling. Account creation, borrowing and withdrawal
remain separate unsupported operations.

The [financial contract](../content/financial-world.md#current-account-selection-candidates)
owns selection/publication and opening. No new Lua export, feature, runtime
contract, catalog key or save body is needed for these C++ bindings.

## Checks and limits

[Finance checks](../../tests/finance.cpp) and their
[fixtures](../../tests/finance.py) cover default geometry, polling, signed deltas,
pause, locale, control identity, dialogs and rollback. Default/shaped row pixels
check complete selected gradients, immediate selection and flat Background fills.
Multi-account cases use
saved worlds at two banks, a non-first current alias, selected totals, a retained
dial during selection, a retained page after another-bank selection, first-Name
lookup after owner projection, selected connection refusal and permission
denial/error, stale and consumed
commands, and saved reopening. These synthetic checks do not establish
physical input, audible output or exact native OpenGL/font raster parity.

## Additional native disassembly

FinanceInterface::Update compares current versus previous balance at
0x08067c54/0x08067c56/0x08067c5c with signed CMP/JG/JL before selecting the
positive/negative format. Both delta branches use 32-bit SUB before signed formatting.
