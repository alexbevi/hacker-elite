# Software market

This record covers the catalogue, purchase handler, payment effects and sales
view. The [current contract](../content/software.md#software-market-contract)
defines selected quotes, balance-change composition and checked publication
through the real Internal Services route.

## Reference and method

Read-only Ghidra inspection on 2026-11-11 uses project `/Users/alex/Uplink.gpr`,
program `/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, image base `0x08048000`,
6,710 functions and analyzed true. Imported SHA-256 matches the original ELF:
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Saved revision is `1792877132011:770c9b27:3`, unsaved false. Manager status and
instances identify the ready Uplink process, PID 9614. Doctor still reports its
basename/exact-path mismatch; exact MCP project/program calls succeed.

Decompiler control flow, callers and ELF32 PT_LOAD address mapping establish
the observations below. All 1,752 table bytes read through MCP match the pinned
ELF. Title/description pointers resolve to NUL-terminated ASCII in that ELF.
The [catalogue record](../../tests/fixtures/software-catalogue.json) preserves every price, size,
version and category in native order, with addresses and description hashes.
It is evidence, not an active pack definition. No executable, full description
dump, private save, Ghidra mutation or native execution is included.

## Catalogue construction

`SOFTWARE_UPGRADES` begins at `0x0818fd00`. Each 24-byte row has six little-endian
32-bit fields:

| Offset | Meaning |
| --- | --- |
| +0 | Canonical title pointer |
| +4 | Software category |
| +8 | Cost in credits |
| +12 | Size in Gq |
| +16 | Integer version, converted to binary32 for installed Data |
| +20 | Description pointer |

`WorldGenerator::GenerateCompanyUplink`, `0x081622c0`, walks 73 rows with a
24-byte stride until offset `0x6d8`. It groups adjacent equal titles into 27
sales, preserving table order. Each new Sale gets SaleTYPE 1 and the stored
software category. Its version array starts with an unused index-0 entry,
description `" "` and cost/size/version -1. Real versions begin at index 1.

`Sale::AddVersion`, `0x08107250`, and `SaleVersion::Set`, `0x08106eb0`, copy the
description and store cost, size and integer version at +8/+12/+16.
`SaleVersion::GetDetails`, `0x08106c10`, returns that stored description.
`CompanyUplink::CreateSWSale`, `0x08103670`, appends to the sales list;
`GetSWSale`, `0x081033e0`, returns null for an invalid list index.
`GetSoftwareUpgrade`, `0x0805a520`, independently scans the same 73 rows by exact
title and returns the first match, not a selected version.

`WorldGenerator::UpdateSoftwareUpgrades`, `0x08154f50`, deletes the old software
sales and rebuilds them from the same compiled table. Its caller is
`World::Load`, `0x08170530`. Loaded inventory is separate from the refreshed
sales catalogue. Reopening a standalone world must not reinstall purchased or
deleted files merely because its active catalogue is prepared again.

The tutorial's immediate purchases are Password_Breaker v1, 1,500 credits and
2 Gq, and Trace_Tracker v2, 600 credits and 1 Gq. Together they leave 900 of the
default 3,000 credits. Those figures come from table rows 56 and 68, counting
from zero, rather than tutorial prose. Other products and versions must remain
available; this is not a two-item tutorial shop.

## Purchase trigger and failure order

`SWSalesScreenInterface::AcceptClick`, `0x080b5770`, first resolves the selected
sale. An invalid selection returns without purchase. For a selected version it
constructs Data with the canonical title, type 2, stored size, encryption and
compression zero, integer version converted to float, and stored category.
It then asks the gateway DataBank for first-fit placement and obtains the
person's total balance.

The exact branch order matters:

1. Continue only if placement succeeded **or** the category is 9, a HUD upgrade.
2. If the cost is affordable, check the category-specific prerequisite below.
   Install the Data, or grant the HUD upgrade, before charging the account.
3. If unaffordable and placement succeeded, report insufficient credits.
4. Otherwise report insufficient memory.

Thus ordinary programs report memory failure before funds or prerequisites.
An unaffordable HUD upgrade also reports memory failure when its table size
has no valid placement, despite an affordable HUD upgrade consuming no memory.
Preserve this default-rule quirk rather than changing to a funds-first check.

| Category | Additional condition or installation |
| --- | --- |
| 5, bypasser | Require HUD_ConnectionAnalysis, bit 2, after capacity/funds checks. |
| 6, LAN tool | Require HUD_LANView, bit 8, after capacity/funds checks. |
| 9, HUD | Grant the title's bit; do not insert Data or consume file memory. |
| Other | Insert ordinary Data at the found placement. |

HUD_MapShowTrace maps to bit 1, HUD_ConnectionAnalysis to 2, HUD_IRC-Client to 4
and HUD_LANView to 8. `Gateway::GiveHUDUpgrade`, `0x08113610`, ORs the bit;
`HasHUDUpgrade`, `0x08113620`, tests it. An unknown HUD title aborts natively;
the new API must reject an unsupported upgrade without a partial charge.
The table's nonzero HUD sizes are still used for the placement query but the
sales row displays 0 Gq.

There is no duplicate/upgrade ownership check, trade-in or refund. Repeated
program purchases create distinct Data entries. Repeated HUD purchases charge
again even though OR-ing the same bit leaves it set.

Success calls `Person::ChangeBalance(-cost, description)` with the exact
description `Uplink Corporation Software sales`, then reveals `Item purchased`.
The handler dirties SWsale 0 through 11, regardless of the actual visible row
count. It makes no explicit success-sound call. Failure plays
`sounds/failure.wav` and reveals one of these captions:

- `You do not have enough memory to store this program.`
- `You do not have enough credits to purchase this program.`
- `You require a HUD_ConnectionAnalysis upgrade before purchasing any bypasser.`
- `You require a HUD_LanView upgrade before purchasing any LAN tools.`

The last caption's spelling differs from the canonical HUD_LANView identity.
Never derive the prerequisite or selected item from translated feedback.

## Connection Analysis HUD

Read-only Ghidra inspection on 2026-11-22 used the same Linux x86 ELF and
verified the SHA-256 above. MCP reported 6,710 analyzed functions and revisions
`1792877132011:57ded7a6:3` for the pane and `1792877132011:57ded7a6:5` for the
toolbar follow-up, with no unsaved edits.

| Native path | Observation |
| --- | --- |
| `HUDInterface::Update` 0x0806a710, `AddUpgrade` 0x0806a5d0, `GetUpgrade` 0x0806a320 | The next HUD update sees bit 2 and registers one toolbar button. The descriptor table at 0x08204960 binds `hud_analyser` to three bitmap states and the analyser click handler. The button starts at x=60, y=H-42, 24x24 and moves to the first free upgrade position starting at x=195 over 700 ms. |
| `HUDInterface::Create` 0x0806b010, `ToolbarButtonDraw` 0x0806c660, `imagebutton_draw` 0x08055b00 | Send Mail settles at x=168 and is 24 pixels wide, leaving a 3-pixel gap before the first upgrade at x=195. Both use the same y=H-42 baseline. The bit-2 descriptor references `hud/analyser.tif`, `hud/analyser_h.tif` and `hud/analyser_c.tif`. The assignment call at 0x0806a6a7 and draw callback at 0x0806a6bf confirm the same clipped, opaque state-image path as the adjacent icons. All three analyser images in the mounted graphics archive are 24×24. The normal image depicts linked computers. |
| `HUDInterface::AnalyserClick` 0x0806c170, `MoveSelecter` 0x0806b990, `LocalInterface::RunScreen` 0x08079ad0 | Clicking it opens local screen 14 and selects the icon. Clicking the selected icon opens screen 0, which plays the close cue. The local pane replaces the previous one without changing the remote page. |
| `AnalyserInterface::Create` 0x08064880, `Update` 0x080638d0, `Remove` 0x080646e0 | The right-hand pane shows the local endpoint. A nonlocal target adds the remote computer's name and up to three security-system positions in native order. A target change clears all old positions and starts a fresh scan. The strict signed branch at 0x08063922 reveals results when wall-clock seconds exceed the captured second by more than three. Later scans use the same interval. Removal retires the pane and its controls. |
| `LocalInterfaceScreen::CreateHeight` 0x0807a350, `GetScaledYPosition` 0x080520e0, `Init_Options` 0x080fe410 | Rechecked at revision `1792877132011:57ded7a6:8`. At 1024×768 the inherited background is (725,187), 296×480. Width uses truncated 29% of screen width. Default height is 300 scaled by H/480. The close heading is a separate control at the top. |
| `AnalyserInterface::Create` 0x08064880 and `Update` 0x080638d0 | A 40×40 local bitmap sits at the upper left and the 40×40 remote bitmap sits at the lower right. At 1024×768 their origins are (748,222) and (964,427). The system images are 32×32 at the route's middle bend, with distinct positions for one, two and three images. Unknown art changes to secure or nonsecure after the scan. Revealed text contains the system name. |
| `SecuritySystem::GetName` 0x0811f660, `AnalyserInterface::ConnectionDraw` 0x08064b80 | The table at 0x081b1548 maps types 0–4 to unknown, proxy, firewall, encrypter and monitor. Enabled, unbypassed systems use the secure icon. The background uses the theme panel gradient and border. A moving white stippled line joins the endpoints and a red stippled outline marks the currently monitored system. |
| `AnalyserInterface::SystemClick` 0x08065010, `TaskManager::SetProgramTarget` 0x080dbce0 | A system icon passes the current computer's Security object and the stable ordinal to the selected task. The analyser itself makes no security changes. |

The Linux disassembly assigns the 40×40 `analyser/localhost.tif` and
`remotehost.tif` images with their `_h` and `_c` states. The 32×32 devices
start with `unknown.tif` and use `secure.tif` and `nonsecure.tif` state
sets after the scan. In revision `1792877132011:57ded7a6:15`, `Update` assigns
these badges through `button_assignbitmaps_blend` at `0x08053120`. That routine
sets full alpha and calls `Image::SetAlphaBorder` at `0x08175000` with the theme
`Background` RGB and zero alpha. `SetAlphaBorderRec` at `0x08174e80` follows
four adjacent pixels with the exact RGB from each edge. Enclosed pixels of the
same color stay opaque. The default retail theme uses black for this key. The
local and remote endpoint icons use the opaque bitmap path.
At `0x08063a1d` the update branches on the enabled and
bypassed bytes. At 0x08063aa0 it calls `SecuritySystem::GetName` for the
caption. Numeric levels belong to the
[remote Security page](criminal-authentication.md#remote-security-settings).

[ConnectionAnalysisPane](../../src/app/connection_analysis_pane.cpp) prepares
these images from the mounted graphics archive and clears edge-connected
background pixels before uploading the badge textures. The standalone panel uses a
292×386 frame, evenly spaced devices, an alternating final caption and an
animated white route with a red outline for the monitored device. State
tooltips pair names with active, disabled or bypassed status. The pane reads
the selected security description and monitor snapshot and uses the SDL
presentation clock for the whole-second scan boundary. Device clicks pass the
current endpoint and ordinal to the selected bypass task.

[HudToolbar](../../src/ui/hud_toolbar.cpp) loads the three analyser bitmaps
through the same archive and opaque drawing path as the other toolbar controls.
The [toolbar fixture](../../tests/hud_toolbar.cpp) checks normal, hovered,
pressed and selected pixels with distinct images and checks the click action.

The [software market fixture](../../tests/software_market_page.cpp) checks
purchase, pane replacement, scan reveal, decoded image pixels, disconnect
and saved ownership. It uses a non-black theme key and checks that the badge
corners show the panel while an enclosed pixel of the same RGB stays opaque.

## Bypass tasks

Read-only Ghidra inspection used `/Users/alex/Uplink.gpr` and the Linux x86
`/Linux/uplink.bin.x86` reference identified above at revision
`1792877132011:57ded7a6:15`. The executable was not run.

| Native path | Observation |
| --- | --- |
| `TaskManager::RunSoftware` `0x080dbd50` | Proxy, Firewall and Monitor instantiate SecurityBypass with type 1, 2 and 4. Software launch assigns the owned version, registers the task and selects it. |
| `AnalyserInterface::Update` `0x080638d0`, `SystemClick` `0x08065010`, `TaskManager::SetProgramTarget` `0x080dbce0` | Device buttons accept a click as soon as they exist, including during scan. The callback passes the remote Security object and index. The task manager consumes the selection. |
| `SecurityBypass::SetTarget` `0x080dad00` | A mismatched type leaves the prior bypass intact. A matching type ends the old bypass and moves its controls onto the device over 1,000 ms. It sets the bypass byte immediately when the installed float version is at least the device's integer level. |
| `SecurityBypass::PauseClick` `0x080db6e0`, `CloseClick` `0x080db620`, `Tick` `0x080dac90` | Pause clears the byte, resume sets it, and Close clears it and removes the task. An active or paused task ends when the captured endpoint changes. |
| `SecuritySystem::Bypass` `0x0811f640`, `EndBypass` `0x0811f650` | Both write the security object's byte at +0x0d. The enabled byte at +0x0c is separate. |
| `SecurityBypass::CreateInterface` `0x080da270`, `ShouldDraw` `0x080db280`, `StatusLightDraw` `0x080db820` | The 32×32 main icon starts at (100,100), with four 12×12 overlays. The mounted art includes a pause button, close button, badge and two lights. Active or paused tasks appear over the analyser or while selected with the game running. The light is green when a bound device is bypassed or disabled. |

Hacker Elite applies the flag to the live security description. It clears the
departing connection's flags at publication so a rapid reconnect cannot
inherit them. The existing CPU dispatch retires the task on its next tick.
The three sold bypass programs reuse the same mounted task art. C++ owns
selection, controls and movement. Lua owns the type and version decision.
[Software contract](../content/software.md#security-bypass-tasks)

## Payment and saved bank log

| Native function | Observed payment contract |
| --- | --- |
| Person::GetBalance, 0x081642c0 | Sum signed account balances across all referenced bank accounts. |
| Person::ChangeBalance, 0x08164610 | Debit the selected current account, not the aggregate. For a negative change that leaves the player's current account overdrawn, generate a 500-credit fine due at midnight seven days later. |
| BankAccount::ChangeBalance, 0x08107ff0 | Change balance at +0xcc, then append an AccessLog to the account's LogBank at +0xd4. |
| BankAccount::SetOwner/Print, 0x08108180/0x08107a50 | Identify the name at +4 as the account owner, distinct from the account number at +0xc8. |
| AccessLog::SetProperties, 0x0811aef0 | Copy world date, source `unknown`, the account owner's name, suspicious value 0 and type 1. |
| AccessLog::SetData1, 0x0811add0 | Copy the charge description, or `Unknown` when the caller passes null. |
| LogBank::AddLog, 0x0811b7b0 | -1 appends at array extent. Store the visible log and a separate original copy. |
| BankAccount::Save/Load, 0x08107af0/0x08107bf0 | Serialize/restore balance, loan and the owned LogBank with account fields. |
| AccessLog::Save/Load, 0x0811a6f0/0x0811a7d0 | Serialize/restore date, source, owner, type, suspicious value and three nullable data strings. |
| LogBank::Save/Load, 0x0811bbb0/0x0811b450 | Preserve sparse log extent and modified originals; an unmodified original is reconstructed from its visible log. |

The balance-change call does **not** put the delta or resulting balance in that
AccessLog. Its second and third data strings remain null from the constructor,
`0x0811b2b0`. Do not claim an amount-bearing transaction record is native.

Eligibility can therefore succeed using other accounts' funds while charging
the current account into overdraft. Read-only reconfirmation on 2026-11-18,
revision `1792877132011:770c9b27:4`, retains this AcceptClick ordering. Standalone
purchases now use selected aggregate queries for captured financial history and
the selected [balance change](fines.md#player-balance-change-candidates) for the
current debit, paired log and any fine. Software, account, fine, mission ID and
RNG publish together after view preflight. Additional-account opening and
current-account selection remain gated. Synthetic default aggregate and custom
single-account eligibility checks remain distinct from complete earned fine UI
acceptance and native runtime parity.

## C++ sales view

`WorldGenerator::GenerateUplinkInternalServicesSystem`, `0x0815f5e0`, connects
the Software upgrades menu choice to page 6 at security threshold 10. That page
is GenericScreen type 9, titles Uplink/Software sales, returning to menu page 1.
Page number 6, screen type 9 and HUD category 9 have different roles.

| Native function | View behavior |
| --- | --- |
| Create, 0x080b4f20; ScreenID, 0x080b4cb0 | Install the headers, sales rows, details, Purchase, Next/Prev Version, Exit Market and scrollbar; reset offset to 0 and selection to -1. Screen type is 9. |
| NumItemsOnScreen, 0x080b4db0 | Visible row count is integer `(graphics_screenheight - 245) / 20`. At 768 pixels it is 26. |
| ClickSWButton, 0x080b5df0 | Select absolute row index plus scroll offset, reset version to 1 and reveal the description over 2,000 ms. |
| NextVersionClick/PrevVersionClick, 0x080b5620/0x080b54e0 | Move only to an existing version, never dummy index 0; refresh description over 2,000 ms and dirty the selected row. |
| ScrollChange, 0x080b5440 | Change visible offset without changing absolute selection or its version. Selection can remain offscreen. |
| DrawSWButton, 0x080b61b0 | Selected sale shows its chosen version; other rows show version 1. Dim only when cost exceeds total balance; capacity and prerequisites do not disable row selection. |
| DrawDetails, 0x080b60d0 | Draw the bordered details panel and current revealed text. |
| ExitClick/EscapeKeyPressed, 0x080b5d30/0x080b5dd0 | Return to the saved screen's next page on the same computer. Escape takes that route and reports handled. |
| EclRegisterCaptionChange, 0x08178780 | Purchase feedback uses byte length times 50 ms, unlike the explicit 2,000-ms description reveal. |

Reference geometry uses Name/Ver/Cost/Size headers at y=30. Rows start at
(20,50), height 17, spaced 20 pixels. For N visible rows, details begin at
(20,50+20N), height 110. Purchase, Next Version, Prev Version and Exit Market
start at y=50+20N, 70+20N, 90+20N and 145+20N, all 72x15.
Row width is GetScaledYPosition(390); button x is GetScaledYPosition(388)-32;
details width is GetScaledYPosition(388)-55. The scrollbar starts at
(GetScaledYPosition(390)+22,47), width 15, height 20N.

These horizontal values deliberately use **Y** scaling. Init_Options at
`0x080fe410` sets factors from width/640 and height/480 through
SetWindowScaleFactor at `0x08052090`; GetScaledYPosition at `0x080520e0`
converts its input multiplied by windowScaleY. Do not substitute width scaling.
Native text offsets within a row are +5/+240/+270/+335 with baseline y+10;
formats are canonical title, `v%d.0`, `%dc` and `%dGq`, with HUD size `0Gq`.
Localized labels/units must keep those game values and identities independent.

## Planned standalone mapping

The following T7b1 design separates the later T7b2 backend from T7b3 UI.
[T7b2 below](#t7b2-implementation) now implements its game/storage side. The
[pack guide](../content/software.md#software-market-contract) owns the public
contract as implementation evolves.

- Selected `org.hackerelite.base:software.market` owns product definitions,
  versions, prices, prerequisite decisions and semantic purchase outcomes.
  Activate through ContentSet::activate for both default and replacement packs.
  One catalogue supplies the quote and purchase; C++ must not duplicate prices
  or title/category prerequisite policy.
- Stable offer IDs and canonical installed titles are distinct from transient
  sale/version indices, bank-local file IDs and translated names. Default data
  preserves all 27/73 rows in order. Catalog IDs cover descriptions and labels;
  engine feedback maps semantic outcomes to fixed localizable messages.
- C++ owns the shop page, selection, scrolling, version controls, reveal/audio
  and return route. It validates files, supported HUD capabilities, arithmetic,
  account/log ownership and software.purchase permission. Session preparation
  owns the rule independently of the page.
- A move-only prepared purchase stages inventory or HUD grant, balance and
  saved log as one candidate. Recheck content/session revision, current access
  epoch/route/grant, account and gateway state before a one-shot commit. Preflight
  the resulting UI before publishing. Failure, cancellation, stale callbacks or
  a selected-provider error must not charge, install, append a log or fall back.
- Native modifies inventory before debiting; standalone publishes the validated
  result atomically to avoid partial failure. Keep default decision/failure order.
  Use the existing upgrades authority for HUD ownership rather than a parallel
  boolean/bitset. Its canonical mapping and any save conversion must be explicit.
- Version the saved account-log contract and convert older valid records to an
  empty log without fabricating prior purchases or rewriting files on inspection.
  Use provider-authorized localizable text for the charge description, retaining
  the default native wording. The exact schema, bounds, primitive Lua signatures,
  feature flag and runtime bump belong to T7b2, with meaningful tests.

## Acceptance and remaining work

T7b2 must check every default catalogue value, the tutorial's 2,100-credit
purchase and full installed metadata, duplicate/repeated HUD purchases, memory/
funds/prerequisite order including the HUD quirk, and the selected custom rule.
Save/restart must retain the debit, log, file identity/placement and HUD ownership.
Failed script, bounds, authorization, stale state and publication checks must
leave all four unchanged. Original logs and mutable copies remain a later log
tool contract; this slice must not claim to implement editing or recovery.

T7b3 must exercise real authenticated menu entry, selection, versions, scrolling,
feedback, localization, cancellation, return and existing Memory/Finance/launcher
consumers, including installed default/custom content. Buying a program does not
establish that its task runs. Password breaking, tracing and file tools remain
T8/T9; chapter-two progression remains unimplemented until its mechanics exist.

This checkpoint validates static Linux reference recovery and documentary/data
consistency. It does not prove retail runtime, raster/audio, physical-input or
other-platform parity. Retail resources stay unchanged. The missing CPU row remains open under T5b, independently of sales.

## T7b2 implementation

Base 0.104.0/runtime v104 implement the selected catalogue/purchase API and
GameSession transaction described in the [pack contract](../content/software.md#software-market-contract).
Full default catalogue metadata and description hashes are checked against the
record above. C++ preserves first-fit placement, owned HUD strings and atomic
account/gateway publication. Record version 4 adds the immutable purchase-log
subset; native null data2/data3 and unchanged originals need no second mutable
authority. Older records convert to empty logs without inventing history.

The current transaction preserves default failure order and custom prices/text.
Selected balance changes now own overdraft effects. Invalid storage and stale
complete-world/access facts reject publication. Mutable paired logs use the
[account contract](../content/financial-world.md#player-account-storage).
The C++ controller below owns market entry, presentation and launcher labels;
known additional accounts now open and Finance publishes selection through the
[account boundary](../content/financial-world.md#current-account-selection-candidates).

## T7b3 C++ market

SoftwareMarketPage now consumes the frozen selected catalogue through Desktop's
real authenticated Software upgrades route. C++ owns the native selection,
version/scroll controls, description/feedback reveal, sound request and menu
return. No new Lua export/host, provider state or saved field is added. The
public UI/catalog contract is in [CONTENT_PACKS.md](../content/software.md#software-market-contract).

Fresh reads of the same analyzed program/revision confirm DrawSWButton's
selected-version and affordability branches, DrawDetails, generic button/text
drawing, default registrations and SgPlaySound. The selected row uses opposed
PanelHighlightA/B corners; selected or hovered rows get a border. Its baseline is
y+10 with offsets +5/+240/+270/+335. Cost alone selects DimmedText. HUD size is
shown as 0Gq. Generic button_draw at 0x08054490 centers using separate integer
halves, x+w/2-textWidth/2, at y+h/2+2. text_draw at 0x08054f10 wraps to the full
button width and draws at +10,+10 with 15-pixel line spacing. The details control
clips that output. EclRegisterButton at 0x08179710/0x081797e0 installs default
press/hover callbacks and the optional tooltip. Static headers preserve those
callbacks, with no release action. SgPlaySound at 0x08173680 loads the chunk,
sets Mix_VolumeChunk to 0x20 of 128 and plays once; its third boolean is unused.
Standalone requests the existing failure sound at gain 0.25, without a loop flag.

At the fixed 1024x768 logical size, the page has 26 rows at x20,y50+20*i,
624x17. Details are 20,570,565x110; actions start at x588 and
570/590/610/665. The scrollbar is 646,47,15x520 and uses the shared
up/down TIFF states. Selection keeps its absolute product and version when it
scrolls offscreen. Only the selected visible row shows the chosen version.

Selection, scrolling and reveal updates prepare and draw a candidate before
replacing accepted presentation. Purchase prepares the GameSession transaction,
resolves and preflights full feedback and rows with the proposed balance, and
reserves the sound queue before commit. The remaining local swaps do not throw.
Failed view preparation leaves the accepted menu/page and game state intact.
The page latches its error and stops actions; Exit/Escape can still return to the
current menu. Session/route/principal and control identity checks reject stale
callbacks. Returning preserves an existing grant; it does not authenticate again.

Product labels resolve through the selected software.market provider's authorized
catalogue IDs in both market and launcher. Canonical installed titles remain
launch identities. Localized launcher fields widen to measured single-line text
within the logical screen, including the wrapping layout's four-pixel inset;
oversized text rejects before controls publish. Native English row widths stay
140/120. Market labels instead retain full values and clip horizontally;
localized action buttons widen from 72 to 124. Localized details wrap within the
panel and clip vertical overflow. These are standalone localization choices,
not claims about native multilingual layout.

Thirty engine-owned software.market.ui IDs cover UI labels, tooltips, units and
semantic feedback. Default feedback follows AcceptClick; denied is authored for
the new rule API. Descriptions use 2,000 ms; feedback uses UTF-8 byte length*50 ms
with whole-grapheme revelation. These UI/catalog-only changes preserve base
0.104.0/runtime v104, gameplay identity and body version 4. Installed tools are still explicitly unavailable until T8/T9.

The public UI contract uses synthetic assets and disposable profiles. It covers
real login/permission/menu entry, native geometry, selected and offscreen versions,
default/custom purchases, live Memory/Finance, selected launcher names, no fake
tool task, decline sound, stale access, failed entry/feedback/rule publication,
explicit save/restart and absence of implicit storage writes. [historical slice log](../STATUS.md#historical-checks) records
executed builds, installed-content/resource checks and their limits. This does
not close the missing CPU-row physical-window report or listening acceptance.
