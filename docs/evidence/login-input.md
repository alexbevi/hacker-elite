# Committed login text input

M6b1 supplies focus, committed UTF-8 editing and field drawing in the live login
window. IME composition presentation, the blinking caret and localized rejection
feedback remain M6b2. No login action rule or Lua operation is introduced.

## Reference and provenance

Live MCP identified `/Users/alex/Uplink.gpr`, `/Linux/uplink.bin.x86`, language
`x86:LE:32:default`, gcc, base `0x08048000`, with 6,710 functions and complete
analysis. Imported and current executable SHA-256 matched
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
The saved revision was `1792877132011:770c9b27:3`, without unsaved changes.
Manager status/instances responded; doctor retained the known basename/path
mismatch. Exact project/program identity was verified through MCP.

The read-only source was clean at
`46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e`.
[The revision record](../source-revisions/2026-11-03-login-input.json) compares
manager, login, field drawing and wrapping inputs with the initial inventory.
The source's later per-field textLimit/reset additions are excluded. This slice
reuses the existing standalone Unicode mechanisms instead of Common key types.

## Native contract

| Function | Address | Verified behavior |
| --- | --- | --- |
| `EclMakeButtonEditable` | `0x08178130` | Appends an existing button's name; does not assign focus. |
| `EclHighlightNextEditableButton` | `0x08178270` | Registration order, first entry from absent/noneditable highlight, wrap at the end. |
| `EclIsButtonEditable` | `0x08178340` | Requires a live control and editable-name membership. |
| `EclMakeButtonUnEditable` | `0x081783c0` | Removes the first matching editable registration. |
| `keyboard` | `0x08050e80` | Return interception precedes generic editing; Escape clears an editable field, Tab traverses, backtick is reserved. |
| `textbutton_keypress` | `0x08054280` | Backspace removes the last byte, Escape clears, generic Return appends LF, other characters append without a pixel-width limit. |
| `LoginInterface::ReturnKeyPressed` | `0x080eb0a0` | Calls ProceedClick and reports handled; Name/Code never receive the generic Return newline. |
| `LoginInterface::Create` | `0x080eb6f0` | Registers Name editable before Code, with no initial focus. |
| `UserIDButtonDraw` / `CodeButtonDraw` | `0x080ead80` / `0x080eabc0` | Native field clipping/fill/border; Code draws one asterisk per caption byte. |
| `text_draw` | `0x08054f10` | Name wrapping, left+10/top+10 baseline and 15-pixel line spacing; shared curserflash deadline belongs to the next slice. |

Focus is the highlighted editable control. Mouse-down changes press, not focus;
dragging still updates highlight through the native motion path recovered in
[pointer evidence](login-pointer.md). Passive controls preserve highlight;
movement outside all controls clears it. Tab changes highlight without requesting
a new tooltip. Shift-Tab still advances. Repetition belongs to the event source.
Arrow, selection and clipboard editing are not native generic commands.

Message boxes block mouse hits only. If a passive hit preserves field focus,
typing/Escape still affect that field. Tab still traverses the underlying editable
list, and login Return still reaches Proceed. A box is not dismissed by Escape
or automatically accepted by Return.

## Standalone mechanism

[LoginInput](../../src/ui/login_input.h) is one scoped input session per window.
It borrows the renderer, manager and fonts, retains ICU data, and owns validated
TextBuffers plus prepared field presentation. The application destroys it before
the window/renderer and screen models. It pairs SDL start/stop even when a response
destroys the input session. Pointer dispatch retains a separate lifetime flag so
it cannot synchronize through a destroyed owner after calling out.

ButtonManager now keeps editable registration order. Removal clears affected
membership/highlight; stale owners cannot remove a replacement's registration.
Login registers Name before Code. SDL key-down handles Tab, Backspace, Escape and
Return/keypad Enter; key-up and ordinary printable key-down do not insert text.
Return uses the retained Proceed up callback, sharing the future selected action
path rather than adding a C++ rule.

Committed text arrives only through [SDL_TextInputEvent](https://wiki.libsdl.org/SDL3/SDL_TextInputEvent).
The session uses [SDL_StartTextInputWithProperties](https://wiki.libsdl.org/SDL3/SDL_StartTextInputWithProperties)
with username/hidden-password type, no autocorrect/capitalization and single-line
input. Window focus loss or noneditable hover stops input; focus regain restores
an eligible highlighted field. Foreign-window events do not edit the fields.
[SDL_SetTextInputArea](https://wiki.libsdl.org/SDL3/SDL_SetTextInputArea) receives
converted window coordinates on focus/draw/resize. The current offset is the
field's start; exact composition/caret placement remains M6b2. Official guidance
and the pinned SDL 3.4.18 headers were checked.

Edits append at the logical end. Backspace removes the final extended grapheme,
including a cluster joined across separate commits. Stored text is not normalized.
Code retains its UTF-8 value and draws one `*` per grapheme. These extend native
byte edits/masking; ASCII behavior is retained. Text payloads containing controls,
line breaks or reserved backtick are rejected atomically, not interpreted as key
commands. Delete/arrow keys remain unbound. Composition events are not presented
or treated as committed text yet; this is not complete IME support.

Preparation validates coverage, metrics and layout before publishing value/caption
and presentation together. Rejection leaves the previous value/frame and exposes
a technical lastError to the controller. It is not logged or shown as untranslated
dialog text. Localized rejection presentation remains M6b2. There is no pixel-width
input limit: long values remain intact and are clipped. The existing legacy/run
rendering ceiling of 65,536 UTF-8 bytes applies, including to programmatic replace;
overflow, missing glyphs and vertically oversized Unicode ink reject the edit.
Code coverage is checked against its displayed mask, not secret glyphs.

Reference ASCII Name uses shared [legacy wrapping](../../src/ui/legacy_text.h)
with its recovered hard-break behavior; Code does not wrap. Non-ASCII/localized
Name uses a single measured bidi/fallback line and clipping, with no horizontal
scrolling. The existing TextBox measurement is reused without a width-fit test.
Native English keeps field geometry, fill, foreground and baselines. Localized
fields retain measured regions and use focus-dependent outlines. Caret drawing
and automatic scrolling are not claimed.

Entered Name/Code are data, not catalog entries. Field labels/tooltips retain
existing base IDs. No behavior ID, Lua signature, host operation, persisted state
or content/runtime version changes. Provider lookup and initial help remain
unchanged. Profile/retirement validation belongs to M7, not this editor.

## Checks and limits

[The contract](../../tests/login_input.cpp) checks hover/Tab registration and
removal, no initial focus, key/text separation, combining commits, grapheme
deletion, masking, stored long values versus clipped pixels, rejected-edit
rollback, modal keyboard routing, foreign-window/focus handling and callback
destruction. Synthetic fonts/resources come from the existing window runner.
Queued SDL commits and renderer readbacks do not establish OS keyboard injection,
live IME behavior, caret timing, full language support or native interactive parity.
Executed preset/backend/install checks are recorded in [historical slice log](../STATUS.md#historical-checks).
