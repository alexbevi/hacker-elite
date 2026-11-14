# Prepared HUD header

Historical implementation record: L1d1 [moves header routing into C++](cpp-hud-header.md)
and retires this UI Lua API. Earlier versioned results remain below.

M11a1 prepares the date/location, logoff and speed/pause portion of the desktop HUD.
It supplies a real rendered/input component; remaining HUD/map/Links composition
must exist before the frontend can publish boot completion or restore booted agents.

## Native and source evidence

Fresh manager status/instances/doctor, PID 9614's Uplink.rep handles and exact MCP
project/program/Program Information identify `/Users/alex/Uplink.gpr`, program
`/Linux/uplink.bin.x86`, x86:LE:32:default, gcc, base 0x08048000, 6,710 analyzed
functions and imported/on-disk SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Saved revision `1792877132011:770c9b27:3` has no unsaved changes. Doctor retains the
known basename/exact-path mismatch; exact MCP metadata/functions succeed. No native
runtime execution or Ghidra mutation was performed.

| Fresh native function | Proven header contract |
| --- | --- |
| HUDInterface::Create, 0x0806b010 | Register close/corner, passive date/location and speed 0..3 with the bounds, tooltips and bitmap names below. Other HUD/map/toolbar construction is outside this component. |
| HUDInterface::Update, 0x0806a710 | Copy Date::GetLongString and current remote-host address into date/location captions; update other HUD services separately. |
| HUDInterface::PauseButtonClick, 0x0806bb50 | Set speed zero, show Message / Uplink is paused / Click Close to continue, bind both title and Close to UnPauseClick and dirty speed icons. |
| HUDInterface::UnPauseClick, 0x0806bbe0 | Remove the modal, set speed one and dirty the four speed controls. |
| HUDInterface::SpeedButtonClick, 0x0806bc40 | Select the integer index encoded in the control ID without resetting Date's tick boundary. |
| HUDInterface::SpeedButtonDraw, 0x0806bcb0 | Force the selected speed's pressed bitmap independently of physical pointer state. |
| HUDInterface::MainMenuClick / CloseGame, 0x0806c910 / 0x0806c7a0 | Invoke close: play close.wav, disconnect/reset, reset remote location, save, set speed zero and return to login. This slice implements an intent only; the checked consumer/audio remain separate work. |
| button_assignbitmaps / imagebutton_draw / Image::Draw, 0x08053400 / 0x08055b00 / 0x08175530 | Load three state images with alpha 0.85, choose the selected/clipped bitmap and draw RGBA with GL_BLEND disabled. Stored alpha does not blend visible RGB. |
| Game::Update, 0x0805ab80 | At speed >0 update world/view/interface in order. UI animation and wall-time autosave remain separate mechanisms. |

| Control | Bounds | Presentation |
| --- | --- | --- |
| hud_mainmenu | 3,4,13,13 | close.tif and _h/_c variants |
| hud_topleftclick | 0,0,3,3 | Invisible alternate logoff target |
| hud_date | 20,3,147,15 | Passive themed, centered small font |
| hud_location | 170,3,90,15 | Passive themed, centered address |
| hud_speed 0..3 | 263+17*i,3,15,15 | hud/speedN.tif and _h/_c variants |

The [nine-path source comparison](../source-revisions/2026-11-04-hud-header.json)
records clean HEAD 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. HUD/Desktop references
establish shared lifetime and request boundaries. Interface image loading applies
alpha 0.85; Button::setImages defaults blend false and Image::draw copies pixels
without blending. Header icons use opaque drawing under their clipped bounds. Reference text centers
with separate integer half-widths and baseline y + h/2 + 2. Source HUD refreshes
while unpaused and emits Desktop::requestLogoff rather than saving itself. Its
full HUD/Desktop, Common, backend, map and audio are not copied.

## Standalone ownership and policy

[HudHeader](../../src/ui/hud_header.h) borrows GameSession, desktop-wide controls,
dialogs, fonts and selected content. It copies initial presentation from a candidate,
loads all fifteen images and validates text before registering controls. Existing
header IDs reject construction; partial failure removes only owned identities.
The view prepares copied textures and draws only this component. The desktop must
preflight its first frame before checked startup publication and draw shared
message/tooltip layers last. It must service each animation and clock once.

The former default Lua module implements
selected `org.hackerelite.base:desktop.header` select/resume/logoff. One validated
speed, pause modal, scoped message or logoff intent stages until successful explicit
nil. Zero effects suppress. Bad result/type/range/scope, duplicate effects, budget,
script failure or cancellation changes no speed and invokes no default fallback.
The pause host opens its dialog and binds responses before setting speed zero.
Both title/Close call selected resume, default speed one. Return leaves it open.
Saved speed zero selects the pause icon without creating a new modal. Speed four
is supported state but has no visible button. Logoff is consumed once with no
save, disconnect or screen replacement in this component.

Callbacks retain weak state. Cancellation closes only the header's own modal and
removes only its control identities; unrelated controls/dialogs and replacement
registrations survive. A failed provider is disabled with the existing action-error
catalog. Script detail stays explicit-only. Modal ownership also blocks direct
activation from bypassing another dialog.

Date formatting reuses calendar catalogs. English retains source centering and
baseline; UTF-8 uses shaped unwrapped lines in the fixed clipped fields. Full text
remains in captions, but long localized dates may clip. Location is the connected
route endpoint or disconnected origin. Selected bitmap state reads the live owner
without changing physical highlight/press. The header never saves, consumes RNG,
advances time or creates a session. Its update does not duplicate the owner clock.

Base 0.24.0/runtime v24 add desktop-header-v1 and reject preceding v23 gameplay
identity unchanged. API 1, wire versions, Lua/numeric patches and dependency/toolchain
pins stay fixed. Native header tooltips/pause text belong to hud.* catalogs, including
en-xa; protocol addresses remain independent of translation. The
[pack guide](../CONTENT_PACKS.md#implemented-m11a1-hud-header) defines exact hosts,
scopes and custom-provider behavior.

## Checks and limits

Synthetic SDL journeys cover date/home/connected location, fast clock integration
without a duplicate tick, forced pressed/opaque pixels, clip restoration, both pause
responses, paused Return, modal blockers, saved paused state, corner/close logoff,
one-shot requests, cancellation and unchanged storage. Custom providers exercise
hidden speed four, suppression, French pause text/resume speed, deferred logoff,
invalid speed/result/scope, staged failure, duplicates, budget and module-time calls.
Late image failure, duplicate IDs and stale cancellation check preparation/ownership.

The first checks rejected numeric catalog segments; keys now use named speed IDs.
Shaping pseudo-locale month names exposed missing ú/ç/í in the old synthetic fallback.
The new original calendar-fallback profile covers those characters. It and both
existing pseudo profiles regenerate byte-for-byte with fontTools 4.68.0; existing
fixtures remain unchanged. These rectangles verify geometry/coverage, not readable
retail letterforms or full-language support.

Exact builds, suites and installed-content/renderer checks are recorded in
[historical slice log](../STATUS.md#historical-checks). The three-platform CI adds the built header
contract against installed base/ICU; remote execution remains unverified. No retail
assets or personal saves are used. Native raster/timing/audio/gameplay parity,
other platforms/minimum compilers, CPU/task UI, remaining HUD/map/Links/Desktop,
checked logoff, startup handoff and audio remain outside this result. The original
checkout and captured source bytes remain unchanged.
