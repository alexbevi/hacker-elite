# Login pointer dispatch

M6a connects the live login window to one C++ ButtonManager, shared with its
message-box owner. It supplies pointer feedback and callback dispatch, not login
action policy or keyboard editing.

## Native and source identity

Live MCP identified `/Users/alex/Uplink.gpr`, `/Linux/uplink.bin.x86`, language
`x86:LE:32:default`, gcc, base `0x08048000`, with 6,710 functions and analysis
complete. Imported and current executable SHA-256 matched
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Functions came from saved revision `1792877132011:770c9b27:3`, without unsaved
changes. Manager status/instances responded; doctor retained the known program
basename/path mismatch. Exact identity was verified through MCP. No Ghidra or
source-checkout writes were made.

The ScummVM reference was clean at
`46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e`.
[The revision record](../source-revisions/2026-11-03-login-pointer.json) compares
consulted files with the initial inventory. Login/menu geometry is unchanged;
later editing/reset and save-error additions remain excluded. The standalone
manager adapts pointer/lifetime mechanisms without Common services.

## Recovered behavior

| Function | Address | Contract |
| --- | --- | --- |
| `EclRegisterButton` | `0x08179710` | Unique case-sensitive names; newest registration is frontmost. |
| `EclRegisterButtonCallbacks` | `0x08179580` | Draw/up/down/move callback slots accept null. |
| `EclGetButtonAtCoord` | `0x08177820` | First hit, with inclusive right/bottom edges and zero-size hits. |
| `EclDrawAllButtons` | `0x08179480` | Oldest first; skips negative origins for drawing, not hit testing. |
| `EclDrawButton` | `0x08179350` | Pressed takes priority over highlighted; disassembly confirms draw arguments false/true for a clicked button. |
| `EclRemoveButton` | `0x081790e0` | Clears affected highlight/press and cancels associated animations. |
| `mouse` | `0x08051640` | Left release clears press before release-position lookup; no capture. |
| `button_click` / `button_highlight` | `0x08053840` / `0x080538b0` | Default press/hover selection; hover requests the control's tooltip. Audio remains M10. |
| `passivemouse` / `mousemove` | `0x08051150` / `0x08051490` | Passive hit dispatch versus scrollbar/cursor motion work. |
| `setcallbacks` | `0x08050bf0` | Registers mousemove as motion handler and passivemouse as passive handler. |
| `GciMainLoop` | `0x08176200` | Every SDL motion invokes both registered motion handlers. Dragging therefore still updates hover. |
| `MainMenuScreen::Create` | `0x080ecae0` | Passive `mainmenu_background` logo registration. |
| `LoginInterface::Create` | `0x080eb6f0` | Normal single-player control order, geometry, tooltips and three-state image families. |
| `UserIDButtonDraw` / `CodeButtonDraw` | `0x080ead80` / `0x080eabc0` | DefaultText border when highlighted/pressed; field fill excludes its rightmost column. |

Null callbacks still consume hits. Passive movement preserves the previous
highlight and tooltip; movement outside all controls clears highlight and
requests blank tooltip text. Down changes press independently of hover.
Programmatic activation uses the retained up callback without clearing press.
Removal clears selection but does not itself request new tooltip text.

The 17 base controls register in this order: passive logo; each sidebar icon
then its label; userid panel, Name, Code, passive message, Proceed, passive help,
roster heading and version. Roster rows remain M7. At 1024x768, New User's label
ends at x=965 and overlaps the icon beginning at x=960. The later label wins
that hit and does not select the icon. Each control has its own state; policy
callbacks will be shared by the icon/label pair when actions migrate.

## Standalone ownership and SDL boundary

[ButtonManager](../../src/ui/button_manager.h) owns shared button registrations,
weak selected references and the last tooltip request. Dispatch retains both
control and callable, permitting removal, callable replacement, manager clearing
or owner destruction. No manager state is read after calling out. An immutable
ID is independent of captions. Repeated registration returns the existing object.
Identity-checked removal lets stale owners release only their own registrations.
Negative extents are rejected; hit arithmetic uses widened sums.

The SDL adapter filters foreign windows and non-left buttons, copies each event,
then uses [SDL_ConvertEventToRenderCoordinates](https://wiki.libsdl.org/SDL3/SDL_ConvertEventToRenderCoordinates).
The official guidance covers window size, logical presentation, scale and viewport,
including coordinates outside the render area. Pinned SDL 3.4.18's implementation
was also inspected. Converted coordinates floor to logical pixels; this preserves
negative letterbox fractions instead of truncating them onto pixel zero.
Non-finite/out-of-range coordinates fail. Motion button-state flags do not suppress
hover, matching the reachable native loop.

LoginControls owns its manager before its MessageBox, so registration teardown
precedes manager destruction. A box stages registrations with rollback, rejects
an existing box, and removes controls by identity. Removing its body ends caption
activity; clearing the manager makes the box inactive immediately. Retained layout
is discarded on the next update or owner destruction, without completion.
An old box cannot remove a replacement using the same IDs. The existing
[message-box rendering/response contract](message-boxes.md) remains in use.

Live startup loads the ten `_h.tif`/`_c.tif` images as one staged set. Missing or
invalid images fail startup with resource diagnostics. Static preview still needs
only normal images. English draws the selected images in the existing native
order and adds recovered field outlines. Localized sidebar hit regions follow
the measured caption boxes; panel/fields/Proceed use the existing localized
presentation. The empty passive message slot keeps its native region pending
action/status layout. These are localization extensions, not a second native map.
Localized Proceed continues using themed text rather than English bitmap art.

Captions/tooltips resolve existing `org.hackerelite.base:login.*` catalog IDs.
There is no new Lua feature, behavior, runtime contract or saved schema. Default
and custom `login.help` selection is unchanged. New User, Options, Exit, Proceed
and retirement rules are not bound yet. Future actions must use selected content
providers; the test's counter callbacks are original synthetic fixtures only.

## Checks and limits

[The contract](../../tests/login_pointer.cpp) checks lifetime, ordering, duplicate
IDs, passive hits, inclusive/zero-size edges, drag selection, release routing,
stale removal and callback-time destruction. In a real SDL window it queues
mouse events through the adapter, checks state-image/field RGB pixels, shared
message-box blocking, resized letterboxing, outside fractions, foreign windows,
right-button filtering and measured pseudo-locale hit regions. Native readback
alpha depends on the window framebuffer format; these opaque presentation checks
compare RGB. Existing image tests retain source/texture alpha coverage.

[The runner](../../tests/login_pointer.py) builds original synthetic resources
outside the checkout. `--native` selects the host video/renderer. These are queued
SDL events, not OS mouse injection into a separately launched application.
Installed live-help checks exercise startup, provider selection and close paths.
They do not prove keyboard/IME, tooltip animation, audio, game actions or native
interactive parity. Actual preset/backend coverage is in [historical slice log](../STATUS.md#historical-checks).
