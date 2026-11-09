# Financial local pane

Historical provider contract. [L1d14](cpp-finance-pane.md) moves Finance framing,
polling and actions to C++; catalogs remain translatable. Desktop navigation and
account dial retain their separate owners.

M11b3d1 implements the FINANCIAL toolbar pane needed to reach account dialling.
It covers one current account, polling, selection and close. It does not implement
the account dial callback or bank pages. The [eight-path source record](../source-revisions/2026-11-05-finance.json)
identifies read-only ScummVM revision 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e.
The initial source inventory is retained. Geometry/column composition is adapted
under GPL-3.0-or-later with the source notice; selected hosts and tests are authored here.

## Native identity and observations

Read-only Ghidra calls verified project `/Users/alex/Uplink.gpr`, program
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, image base 0x08048000, analyzed and
idle with 6710 functions. Imported SHA-256 is
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Saved revision was `1792877132011:770c9b27:3`, with no unsaved changes. Manager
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
| DrawAccountButton 0x08068e10 / DrawAccountsTitle 0x08068fe0 | Selected current account has gray 0.4/0.6 gradient with float alpha 0.85; white hover border. Heading underline uses title color. |
| FinanceInterface::TitleClick 0x08069050 / LocalInterface::RunScreen 0x08079ad0 | Close selects local None, clears HUD selection and requests close.wav. Finance is local screen 9; only local IDs 16/17 force expanded-map collapse. |
| ClickAccountButton 0x08068aa0 / AfterPhoneDialler 0x080687c0 | Account mode retains bank address/account number, disconnects/resets before dial, resets again after it, establishes Name/Security and opens bank screen 3. This is the next slice, not an implemented capability here. |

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

The selected transient `org.hackerelite.base:desktop.finance` rule owns initial
presentation IDs, poll cadence, previous-balance sentinel, signed 32-bit delta
and action requests. C++ exposes a copied account snapshot, formats typed named
arguments and prepares text/control publication. It does not parse translated
captions to recover balance. Native supports several accounts; the migrated
SessionState supplies exactly one. Its bank field is the existing host address,
not a newly synthesized display-name database. Delta arithmetic intentionally
follows native 32-bit behavior rather than the source adapter's int64 delta.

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

The [pack contract](../CONTENT_PACKS.md#implemented-m11b3d1-financial-local-pane)
and [provenance](../../packs/org.hackerelite.base/provenance/finance.json) map the
new hosts, semantic IDs and compatibility boundary. All 13 IDs have translator
context. Plain title/headings/tooltips/loading map to Create. Typed total and
account number/bank/balance/delta patterns map to Update, retaining visible
English punctuation and ungrouped integer amounts. Resource path close.wav,
control IDs and action IDs remain independent of localization.

`desktop-local-v1` adds selected navigation set_local(finance/none) and extends
its existing play_sound grant to a staged local change. Pane/title/toolbar
requests use the selected navigation path. The account row currently reports
that selected destination is unavailable; it never fabricates authentication,
connection or success. Runtime v44 and base 0.44.0 capture the new execution
contract; API 1, Lua/numeric patches, session fields and wire versions stay fixed.

## Checks and limits

[Finance contracts](../../tests/finance.cpp) and their
[custom pack fixtures](../../tests/finance.py) separate default geometry/poll/
32-bit/sentinel/pause/mode/lifetime checks from replacement, suppression, scoped
host, typed-result, budget and rollback checks. They compare session bytes and
profile bytes/mtimes. A failed close keeps the accepted pane and discards its
attempted cue. Scoped dialogs retire with their owner; unrelated overlays survive.
[Frontend checks](../../tests/desktop.cpp) exercise real input/polling/close delivery.
Commands and final platform/install results are recorded in [progress](../../PROGRESS.md).

Synthetic checks and read-only control flow are not native interactive, visual,
audible or gameplay parity. Physical audio, exact legacy font/GL rendering,
multiple accounts, account dial/menu/overview, transactions, loans/interest,
full simulation and other-platform execution remain outside this slice.
