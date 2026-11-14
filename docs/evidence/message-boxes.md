# Message boxes

M5c3 supplies the C++ UI mechanism used by later login actions. It does not add
a retirement rule, Lua operation or new default-help trigger. Initial login help
is a separate caption, as established in [help evidence](login-help.md).

## Reference and source

The responding project was `/Users/alex/Uplink.gpr`, open program
`/Linux/uplink.bin.x86`, x86:LE:32:default, gcc, base `0x08048000`, 6,710 functions,
analysis complete. Imported and current executable SHA-256 matched
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
The saved revision was `1792877132011:770c9b27:3`, without unsaved changes.
Manager status/instances identified the ready MCP process; doctor reported the
known program-basename/path mismatch. Project and program were verified directly
through MCP. No Ghidra changes were made.

The read-only ScummVM reference was clean at
`46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e`. Message-box ownership, gradient sampling
and ASCII wrapping adapt `engines/uplink/message_box.cpp`, `button.cpp` and
`text.cpp`; the drawing/dispatch source was checked against native functions.
Copied implementation notices remain in the C++ source. The source's save-error
helper is outside this slice. The [revision record](../source-revisions/2026-11-03-message-boxes.json) documents
source drift and the excluded helpers. The original inventory remains intact.

## Recovered contract

| Native function | Address | Observed behavior |
| --- | --- | --- |
| `create_msgbox` | `0x08052570` | Rejects while visible; 200x140 panel, title/body/Close registration and caption animation. |
| `create_yesnomsgbox` | `0x08052280` | Same guard; 300x140 panel with separate Yes/No responses. |
| `isvisible_msgbox` | `0x08052180` | Presence of `msgbox_background` identifies a visible box. |
| `remove_msgbox` | `0x080521d0` | Removes background, panel, title, text and any response controls. |
| `closeclick_msgbox` | `0x08052270` | Calls removal. |
| `draw_msgboxbackground` | `0x08052080` | No drawing; the full-screen control only blocks mouse hits. |
| `draw_msgboxbox` | `0x08052a20` | Alternating PanelBackgroundA/B corners, then PanelBorder. |
| `border_draw` | `0x080529a0` | Line loop at left/top and right/bottom minus one. |
| `button_draw` | `0x08054490` | Clicked, highlighted, normal palette priority; centered caption at top + height/2 + 2. |
| `text_draw` | `0x08054f10` | Clip, no fill; wrapped lines at left + 10 and top + 10 + 15*i. |
| `wordwraptext` | `0x08054760` | Average alphabet-width budget; LF/space wrapping; unbroken hard splits lose the final budget byte. |
| `EclRegisterButton` | `0x08179710` | New buttons enter the front of the hit list; registration supplies default callbacks. |
| `EclGetButtonAtCoord` | `0x08177820` | First matching hit, including right and bottom edges. |
| `mouse` | `0x08051640` | Unclick before release-position lookup; no press capture. |
| `passivemouse` | `0x08051150` | Runs the current control's move callback; a passive hit preserves highlight/tooltip. |
| `button_click` / `button_highlight` | `0x08053840` / `0x080538b0` | Select clicked/highlighted state; the latter requests its tooltip. Click sound remains later audio work. |

The panel is centered at integer screen width/2, top at height/3. Relative to
its left/top, title bounds are `(2,2,width-5,15)`, body `(2,20,width-5,80)`.
Close is `(center-50,top+110,100,15)`. Yes and No start at center-116 and
center+16, with the same size. The title always dismisses. A missing response
callback dismisses; a supplied callback replaces dismissal and decides whether
to close. Background, panel and text have null mouse callbacks but block older
controls. Blocking is mouse-only. Escape does not dismiss the box, and native
keyboard handling of underlying fields continues.

Disassembly at `0x080547ba` through `0x080547cf` switches the x87 control word
to truncation before converting the character budget. The standalone wrapper
uses the source adapter's positive integer `width * 52 / alphabetWidth` quotient;
it does not use nearest-integer rounding or split Unicode bytes.

Removal cancels the text animation without completion through `EclRemoveButton`
at `0x081790e0`. The default caption request uses 50 ms per byte; its arithmetic
and ownership are detailed in [caption evidence](login-help.md). Standalone
reference ASCII keeps that timing; localized text uses 50 ms per grapheme.

## Standalone mapping

[MessageBox](../../src/ui/message_box.h) owns one staged state and caption request.
`show`/`showYesNo` return false without inspecting another request while visible.
Failed preparation publishes nothing. Close or destruction releases the state
and pending reveal without completion. Responses retain the same callable across
dispatch, allowing mutable callbacks, box replacement and owner destruction.
Dispatch never touches the owner after calling out. M6a now connects this path
to the screen's shared [ButtonManager](../../src/ui/button_manager.h); construction
borrows that manager. [Pointer evidence](login-pointer.md) records registration
rollback, global selection and identity-checked teardown. There is one dispatcher
for the box and underlying controls.

The view borrows renderer/fonts and snapshots theme colors. It paints over the
existing frame, intersects/restores the caller clip, and caches bounded gradient
textures. Sampling adapts the source's recovered top-left/bottom-right split and
0.375 native vertex offset. Native English uses unsigned-byte metrics, the
recovered wrapping and clipped fixed baselines. This establishes a backend
adaptation, not exact native OpenGL rasterization parity.

Localized/custom text uses the same [measured TextBox](../../src/ui/text_box.h)
as CatalogLogin, including fallback, bidi and retained whole-message offsets.
The full body is checked before opening; prefixes retain its baseline and line
height and are checked again before replacing visible layout. Overflow or absent
coverage is an error. Localized body text gets ten-pixel horizontal insets and
two-pixel vertical insets inside the native body clip. Labels remain centered.
These measured fitting rules are localization extensions; no scrolling or font
shrinking is invented. The logical screen must fit the native panel at height/3,
requiring at least 300x210.

Labels/tooltips resolve the existing base `ui.messagebox.*` IDs through CatalogSet.
Title/body arrive as owned CatalogSelection values, including formatted results.
A future rule must resolve them through its selected provider's scoped ContentSet
lookup/formatting. No control is identified by translated text. There is no new
behavior ID, Lua entry point, host operation or persistent schema here, so the
pack/runtime versions and gameplay fingerprint contract stay unchanged.

## Acceptance boundary

[The contract](../../tests/message_box.cpp) uses original synthetic fonts/content
and an actual SDL window/renderer. It checks reference geometry/gradient samples,
passive pixels and input, native first/full caption frames, state palettes,
inclusive release routing, hard-break byte loss and space wrapping,
default/supplied responses, callback retention,
replacement/destruction, cancellation, clip restoration, translated labels,
grapheme reveal and rejected overflow. [The runner](../../tests/message_box.py)
constructs a French translation contribution and runs outside the checkout.
`--native` selects the host video/renderer instead of CTest's dummy/software pair.

These checks do not establish retirement/profile behavior, keyboard integration,
tooltip animation, audio, arbitrary-language font coverage or native-executable
interactive parity. M6a supplies general controls and SDL pointer integration; M7 owns
profile/retirement policy. Executed build/backend coverage is recorded in
[historical slice log](../STATUS.md#historical-checks).
