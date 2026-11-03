# Login composition and caret

M6b2 completes the local editing mechanism with preedit presentation, candidate
positioning, the native Name cursor and catalog-owned rejection feedback. It adds
no login action, profile policy, Lua operation or persisted state.

## Native reference

The read-only session verified project Uplink at `/Users/alex/Uplink.gpr`, program
`/Linux/uplink.bin.x86`, `x86:LE:32:default`, gcc, base `0x08048000`, 6,710 analyzed
functions. Program Information records executable SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Metadata identified the pinned Linux retail executable. The saved function
revision remained `1792877132011:770c9b27:3`, without unsaved changes. Manager
doctor still reports its basename/path mismatch; exact-path MCP queries succeed.

`text_draw` at `0x08054f10` reads the shared `curserflash` at `0x08206564` using
whole wall-clock seconds. Disassembly at `0x08055092..0x0805509d` subtracts one
from the deadline and uses signed JL to select the hidden path. Otherwise it
appends `_` to a temporary caption before word wrapping. At
`0x080550ee..0x080551d2`, reaching the deadline causes another time read followed
by storing now + 2. This order gives a visible first draw, hidden subsequent
draws in that second, and visible draws at deadline minus one. Typing/focus do
not reset the deadline.

`UserIDButtonDraw` at `0x080ead80` calls that text path. `CodeButtonDraw` at
`0x080eabc0` draws a temporary mask directly through GciDrawText; it has no cursor
clock or underscore. Those two functions were re-decompiled in this session.
The consulted [source revision](../source-revisions/2026-11-03-login-composition.json)
records the source cursor and ownership mapping. The original checkout stayed
clean at `46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e`.

## Standalone input contract

ButtonManager owns the shared whole-second deadline; clear/removal does not reset
it. LoginInput asks for a cursor only on a focused, unpressed Name field in the
focused window. Reference ASCII appends a temporary underscore before legacy
wrapping. The stored value never changes. Unicode/localized Name uses a vertical
caret at the shaped logical end. Code retains the native absence of a committed
cursor. The event loop uses timed waits while Name can blink, even after caption
animations finish. The app samples the wall clock once per frame; native makes
repeated time calls, so a second ticking over during one draw is not reproduced.

IME is an explicit extension to native byte editing:

- `SDL_EVENT_TEXT_EDITING` stages committed text plus the preedit suffix through
  the existing coverage, grapheme, bidi and fallback preparation. Neither field
  value nor caption changes. The preview uses a single measured line, even when
  its text is reference ASCII. Code masks the combined grapheme count and needs
  no coverage of secret glyphs.
- A thin underline marks preedit clusters; selected clusters get a second line.
  The caret is visible throughout preedit. SDL start/length count Unicode scalar
  positions, not UTF-8 bytes. They convert to bytes, then snap outward to whole
  graphemes and shaped clusters. A ligature is not split into invented advances.
  A combining preedit may therefore decorate a cluster that starts in committed
  text. At a bidi boundary the following cluster's leading edge wins.
- Empty preedit cancels the preview. Only `SDL_EVENT_TEXT_INPUT` publishes a
  committed suffix, once, through validated replacement. Preedit keystrokes do
  not edit committed text or invoke Proceed. Escape first dismisses composition;
  a later Escape has the native clear behavior. Tab cancels before traversing.
  Focus loss/change, removed controls and successful programmatic replacement
  cancel preedit. Foreign-window/unfocused events do not edit either value.
- Candidate positioning uses the same shaped cluster edges as drawing. SDL gets
  the field rectangle and current cursor offset in window coordinates, including
  resize/letterbox conversion. An offscreen logical end clamps to the field edge.
  Fields still clip long values; this slice adds no scrolling, arbitrary caret
  navigation, selection or clipboard commands for committed text.

Official [SDL_TextEditingEvent](https://wiki.libsdl.org/SDL3/SDL_TextEditingEvent),
[SDL_SetTextInputArea](https://wiki.libsdl.org/SDL3/SDL_SetTextInputArea) and
[SDL_ClearComposition](https://wiki.libsdl.org/SDL3/SDL_ClearComposition) guidance
was checked alongside pinned SDL 3.4.18 headers. Before initializing SDL, live
login sets [SDL_HINT_IME_IMPLEMENTED_UI](https://wiki.libsdl.org/SDL3/SDL_HINT_IME_IMPLEMENTED_UI)
to `composition`. The engine draws preedit; native components still own candidate
lists. Platform IMEs may consume key events; the controller handles those SDL
delivers while composition is active.

## Rejection text and ownership

Invalid/unsupported edits preserve the committed value and prepared field. The
controller retains a technical diagnostic and requests the existing Close box
using `org.hackerelite.base:ui.input.rejected.title` and `.body`. Both are authored
standalone strings, recorded in [pack provenance](../../packs/org.hackerelite.base/provenance/login-input.json),
with English and pseudo-locale entries. They interpolate no input or diagnostic.
A visible message box keeps its current message instead of being overwritten.
Its existing timing, response and mouse-only blocking contracts still apply.

LoginInput borrows the message-box owner as well as manager/fonts/devices; these
outlive the session. No arbitrary callback is introduced by rejection. A failed
preedit keeps an active IME shield until cancel/commit, even if it has no drawable
preview. Catalog/layout errors in the rejection box remain explicit errors;
they do not silently switch language. Catalog additions do not alter gameplay
identity, the runtime contract or pack version.

## Checks and limits

The extended [input contract](../../tests/login_input.cpp) checks native clock
order, blinking pixels without stored underscores, no Code blink, combining and
RTL preedit, scalar offsets, selection marks, commit/cancel/focus routing, masked
secret previews, candidate resize coordinates and English/pseudo rejection boxes.
Ligature and invisible-bidi cases check empty selections and stable cursor edges.
Fonts/resources are synthetic; the Arabic outlines establish geometry, not
readable Arabic typography. Existing lifetime, byte-limit and clipped-rendering
checks remain in the same executable.

Executed presets/backends/install checks are in [PROGRESS.md](../../PROGRESS.md).
Queued SDL events and renderer readbacks do not prove OS key injection, native
IME candidate selection on every platform, readable coverage for every language,
or native interactive parity. Native evidence here covers Linux retail only.
