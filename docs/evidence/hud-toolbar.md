# Prepared HUD toolbar

The six initial controls share the toolbar with the optional
[Connection Analysis upgrade](software-market.md#connection-analysis-hud).
See [Desktop evidence](desktop.md) for pane ownership and entry.

## Native and source evidence

The toolbar recovery used the same Linux x86 binary and saved Ghidra revision
`1792877132011:770c9b27:3` as the [HUD header](hud-header.md#native-and-source-evidence).
The queries were read-only and no native runtime was executed.

| Fresh native function | Proven contract |
| --- | --- |
| HUDInterface::Create, 0x0806b010 | Register software first, then hardware, memory, status, finance and sendmail. Software bounds are 3,height-70,53x53. Five toolbar controls begin at 60,height-42,24x24 and move to x=60+27*i over 200+100*i milliseconds. Captions/tooltips and bitmap stems follow the table below. |
| HUDInterface::ToolbarButtonDraw, 0x0806c660 | Image-only button draw with white color. |
| HUDInterface::HighlightToolbarButton / UnHighlightToolbarButton, 0x0806b8e0 / 0x0806b840 | Selected normal/highlight/click images become original click/click/normal, then restore on unhighlight. Physical press still matters. |
| HUDInterface::HardwareClick / MemoryClick / StatusClick / FinanceClick / SendMailClick, 0x0806c490 / 0x0806c3f0 / 0x0806c350 / 0x0806c2b0 / 0x0806c210 | Same selected button requests local none; otherwise local IDs 3/6/7/9/11. |
| HUDInterface::SoftwareClick / SWInterface::ToggleSoftwareMenu, 0x0806c780 / 0x08080760 | Toggle the independently owned software launcher. Its categories, contents and audio are excluded here. |
| EclRegisterMovement / EclRegisterAnimation, 0x08178870 / 0x08178450 | Capture source/target and stored binary32 rates. Normalize zero duration to one; honor the independent animation flag. |
| EclUpdateAllAnimations, 0x08178a20 | Update movement before deadline; snap at equality or with animations disabled, then remove the animation. |
| imagebutton_draw / Image::Draw, 0x08055b00 / 0x08175530 | Clip/select state image; draw RGBA with GL_BLEND disabled. Loaded alpha 0.85 does not blend visible RGB. |

Movement disassembly resolves decompiler rounding ambiguity. At 0x08178da7 the
stored float x rate is multiplied by elapsed time; 0x08178db1 selects truncation,
0x08178dba converts displacement and 0x08178dc3 adds the origin. The y sequence at
0x08178dd8/0x08178de4/0x08178deb/0x08178df4 does the same. Standalone uses caller
uint32 UI milliseconds rather than native fractional accurate time. Its unsigned
half-range prestart/wrap guard follows the source adapter convention; this is not
a claim of submillisecond native runtime parity.

| Action / bitmap stem under graphics/hud | Native label | Native tooltip |
| --- | --- | --- |
| software / software | Empty | Run a software application |
| hardware / hardware | Hardware | Show the hardware installed in your gateway |
| memory / memory | Memory | Show your memory banks |
| status / status | Status | Show your status in the World |
| finance / finance | Finances | Show your financial situation |
| send-mail / newmail | New Mail | Send an email |

Image stems use .tif, _h.tif and _c.tif. Captions/tooltips are catalog text;
action IDs and resource paths remain independent of display text.

## Standalone ownership and policy

The [pack view](../content/runtime.md#hud-toolbar) uses the same registration
order, image variants and durations. The [desktop route](../content/runtime.md#desktop-pane-routing)
toggles software independently of the selected pane. The [desktop adapter](../../src/app/hud_toolbar.cpp) blocks input
under a modal and holds one request until consumed. Desktop acknowledges
selection only after preparing the destination. Failure leaves the old pane
selected. Cancellation drops any outstanding request.

[ViewCanvas](../../src/app/view_canvas.cpp) advances the slides independently
of the game clock. Desktop can rebase them before the first update. The
upgrade controls attach during purchase preparation so a failed purchase
can restore the previous controls. Removing the upgrade clears its pending
request and selection. These bindings and selection are transient.

## Checks and limits

The [Lua cases](../../tests/lua/ui/widgets/hud_toolbar_test.lua) cover pane
toggles, launcher independence and routing overrides. The [SDL fixture](../../tests/hud_toolbar.cpp)
checks overlapping hits, movement, clock wrap, selected and pressed pixels,
modal ownership, translated tooltips, cancellation, rollback and reinstall.
The [market check](../../tests/software_market_page.cpp) exercises a purchase
and opens the pane. Synthetic assets do not establish retail raster parity.
