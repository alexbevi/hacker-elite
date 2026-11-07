# Prepared HUD toolbar

Historical M11a2a record. [L1d2](cpp-hud-toolbar.md) retires this Lua API and
records the current C++ owner and checks.

M11a2a supplies six rendered/input controls with owned navigation intents. Actual
pane/menu consumers and desktop entry remain separate work.

## Native and source evidence

Fresh manager status/instances/doctor, PID 9614's Uplink.rep handles and exact MCP
project/program/Program Information identify `/Users/alex/Uplink.gpr`, program
`/Linux/uplink.bin.x86`, x86:LE:32:default, gcc, base 0x08048000, 6,710 analyzed
functions and imported/on-disk SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Saved revision `1792877132011:770c9b27:3` has no unsaved changes. Doctor retains the
known basename/exact-path mismatch; exact MCP metadata/functions succeed. No native
runtime execution or Ghidra mutation was performed.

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

Each stem uses .tif, _h.tif and _c.tif. Captions/tooltips are catalog text;
stable action IDs and resource paths are not translated. The
[three-path source comparison](../source-revisions/2026-11-04-hud-toolbar.json)
records clean HEAD 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e and reference HUD/header
and ButtonAnimation contracts. No full HUD/Desktop, panes/launcher, Common, save
backend or audio is copied.

## Standalone ownership and policy

[HudToolbar](../../src/ui/hud_toolbar.h) shares controls/dialogs with HudHeader and
the future desktop. It checks contract/IDs, evaluates five durations, validates
catalog text and decodes all eighteen images before registering controls.
HudToolbarView prepares copied textures and draws only its owned images opaquely,
restoring caller clip state. The owner preflights destination rendering before
startup publication, rebases UI start before first update without Lua/allocation,
routes shared input once, and services overlays once. Toolbar movement does not
advance the game clock and is independent of pause or modal state.

The retired default Lua owns
`org.hackerelite.base:desktop.toolbar` durations and same-button close policy.
C++ passes clicked and acknowledged selected actions, stages one validated
navigation or provider-scoped message, and publishes only after successful nil.
Zero effects suppress. Errors, bad results/actions, duplicate effects, budget and
cancellation discard staged work without fallback. Failure disables the VM with
common action feedback and a one-shot explicit diagnostic. A visible modal blocks
activation. One pending request is retained until consumed; later clicks cannot
replace it. These hosts cannot mutate sessions, consume RNG, save or open screens.

Destination acknowledgement is a standalone ownership API, not a recovered native
screen API. The future desktop prepares a real destination before setSelection;
failed preparation retains its old pane/selection. Software requests are separate
from local selection and cannot be acknowledged as a selected pane. No fake pane
or desktop is published. Weak callbacks, identity-scoped removal and owned-modal
teardown preserve unrelated header/dialog/replacement controls. Cancellation
discards a pending intent. Selection and VM locals are transient, not saved state.

Base 0.25.0/runtime v25 add desktop-toolbar-v1; v24 gameplay records reject
unchanged. API 1, wire formats, Lua/numeric patches and dependency/toolchain pins
stay fixed. Base catalogs include native text and authored en-xa strings. Custom
providers use the same selected API. See the
[pack guide](../CONTENT_PACKS.md#implemented-m11a2a-hud-toolbar) and
[provenance](../../packs/org.hackerelite.base/provenance/hud-toolbar.json).

## Checks and limits

Synthetic SDL checks cover overlapping initial controls/newest hit, stored-float
movement, deadline equality, zero normalization, disabled animation, prestart and
wrap behavior, alternate height, selected RGB/state pixels including physical
press, default destinations, same-button closing, independent software intent,
acknowledgement, pending-request retention and unchanged profile/session storage.
Composed header/shared modal checks exercise identity-scoped teardown and blockers.
Custom providers separately exercise suppression, redirection, deferred localized
messages with retained VM locals, staged error/wrong result/duplicates, unknown
actions, instruction budget, bad duration/range/type, module/duration host scope,
missing feature and incompatible export signatures. Duplicate IDs, late missing
image and cancellation check preparation/ownership.

Exact builds, suites, installed-content/renderer checks and platform limits are
recorded in [PROGRESS.md](../../PROGRESS.md). CI configures the built toolbar
harness against installed base/ICU on its existing three platforms; remote jobs
were not run. Public checks use authored images/fonts/data, no retail assets or
personal saves. Native raster/timing/audio/gameplay parity, notification rows,
CPU/tasks, actual panes/launcher, compact map, Links, frontend desktop entry,
startup save/retry and checked logoff remain outside this result. The original
checkout and captured source bytes remain unchanged.
