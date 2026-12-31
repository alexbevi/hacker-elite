# Prepared HUD header

See [Desktop evidence](desktop.md) for the assembled view and the
[header contract](../content/runtime.md#hud-header) for pack controls.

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

Header images draw opaquely under their clipped bounds despite image alpha
metadata of 0.85. Text centers with separate integer half-widths and baseline
y + h/2 + 2. Logoff is a Desktop request, not a save performed by the header.

## Standalone ownership and policy

The [view adapter](../../src/app/hud_header.cpp) prepares the modal before
requesting speed zero so a failed translation cannot strand a running game
in pause. The game entry chooses the dialog during restored desktop
preparation. The default Lua header holds the date and location during paused
frame updates. Speed four has no icon in the default pack. English keeps the integer
centering and baseline above. Localized labels use shaped text clipped to
the field while the full caption stays available.

## Checks and limits

The synthetic calendar fallback includes ú, ç and í for localized month
names. The fontTools 4.68.0 fixture uses rectangles to test geometry and
glyph coverage, without reproducing retail letterforms.

The [SDL check](../../tests/hud_header.cpp) uses synthetic bitmaps and fonts.
It checks selected pixels, clip restoration, location publication, ownership
and clock integration. The [Lua scenario](../../tests/lua/scenarios/hud_header.lua)
covers pause input, replacement controls and a paused save reopened through
Login. These checks do not establish retail raster, timing or audio parity.
