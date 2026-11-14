# Shared hover tooltips

M6c1 adds the manager-owned tooltip to live login and shared message boxes. It
uses existing catalog text and the existing grapheme reveal clock. No login
action, game-policy rule, script API or new string is introduced.

## Reference

Read-only MCP verified project Uplink at `/Users/alex/Uplink.gpr`, program
`/Linux/uplink.bin.x86`, `x86:LE:32:default`, gcc, base `0x08048000`, 6,710 analyzed
functions. Program Information records executable SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d` and the pinned
Linux retail executable path. The saved function revision remains
`1792877132011:770c9b27:3`, without unsaved changes. Manager status/instances
responded; doctor retains the known basename/path mismatch. Exact program-path
MCP calls succeeded.

| Function | Address | Reverified contract |
| --- | --- | --- |
| `tooltip_update` | `0x08052c90` | Lazy `(0,height-15,500,15)` text button, null mouse callbacks, sent to back; cache request in tooltip member; equal strings do nothing. |
| `tooltip_callback` | `0x08052070` | Clears the active tooltip animation index on completion. |
| `button_highlight` | `0x080538b0` | Highlights the control and requests its copied tooltip before updating the current-name cache. |
| `passivemouse` | `0x08051150` | No hit clears highlight and requests one space; an existing control receives its own mouse-move callback. |
| `EclButtonSendToBack` | `0x08178190` | Reorders registration behind other controls. |
| `EclRegisterCaptionChange` | `0x08178780` | Default duration is 50 ms times target byte length. |
| `textbutton_draw` | `0x080554b0` | Clips, clears Background, calls text_draw; state border only when highlighted/pressed. |
| `clear_draw` | `0x08052ae0` | Background quad spans the full supplied width/height. |

A different request cancels the prior animation. Exactly one space assigns a
space immediately and clears the current-name cache. Empty text starts a
zero-rate caption request, so it preserves the visible prefix. Default hover
requests every time, but equal cached strings do not restart. Passive/null-move
hits and Tab do not request a tooltip. The tooltip itself is passive and can
therefore preserve highlight when the mouse moves over its bar. Removing a source
control leaves the tooltip's owned text/reveal intact. Removing the tooltip
target or clearing the manager cancels it without completion work.

[The revision record](../source-revisions/2026-11-03-tooltips.json) compares five
consulted source files with the initial inventory. The original checkout stayed
clean at `46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e`. Later reset/text-limit additions,
generic animation queues and movement/resize are excluded.

## Standalone ownership and presentation

ButtonManager owns optional CPU [Tooltip](../../src/ui/tooltip.h) state configured
with retained ICU data, borrowed fonts, locale and logical screen height. The
fonts outlive the manager. Live login enables the service; ordinary offscreen
managers remain disabled. Configuration survives clear, while the actual passive
`tooltip` control is created only on the first request and placed first in drawing
order. Target removal cancels by identity; stale owners cannot remove a replacement.

Hover requests run synchronously, preserving replacements within one event batch.
SDL's integer millisecond clock is sampled at dispatch; deterministic callers can
pass a timestamp to requestTooltip. The service uses CaptionReveal's already
verified float/truncation order, whole graphemes, clock-wrap contract and disabled
animation completion. One space and empty requests keep their distinct native
meanings. A visible prefix remains unchanged at registration until update.
The manager's tooltip getter reports the last request, with one-space clearing
exposed as empty; the bar retains the separate visible prefix.

Nonempty targets prepare coverage/layout before replacing the cached request.
Failures leave the old target, visible prefix and pending work intact. The existing
65,536-byte rendering ceiling applies; the prepared text must fit the screen.
Reference English ASCII keeps the native 500x15 bar, average-width wrapping,
clipping, DefaultText, left+10/top+10 baseline and 15-pixel line spacing. The bar
has no cursor or state border because all its mouse callbacks are null.

Localized/non-ASCII targets use measured bidi/fallback wrapping in a 480-pixel
text region. The 500-pixel bar grows upward from the screen bottom to fit the full
target with two-pixel vertical padding. Its full-target baseline, height and line
spacing stay fixed through prefix reveal. This is an explicit localization
extension; English geometry remains unchanged. Oversized text/ink and missing
glyphs fail explicitly, without switching language. One-space clearing restores
the small blank bar.

TooltipView owns SDL glyph textures separately from the manager's CPU state.
Both reference/localized scene renderers invoke it after clearing the background
and before painting controls; fields and message boxes also stay in front. This
preserves back stacking even for a tall localized bar. The view intersects and
restores the caller's clip. The event loop uses timed waits while reveal is active.
Shared TextBox preparation and the legacy wrapper now belong to the UI library,
used by tooltips, fields and dialogs; UI depends on paragraph layout without a
reverse dependency.

## Pack mapping

Control labels/tooltips still come from the existing selected base/translation
catalogs. This is a reusable UI mechanism, so the default 50-ms reveal pace lives
with the shared caption service. It is not a second implementation of a gameplay
rule. Initial help still runs through its selected `login.help` provider. No Lua
feature, runtime tag, pack version, gameplay fingerprint input or saved schema
changes. Future actions and explicit tooltip clearing must use the shared manager
request path, not replace its internal control caption/cache directly.

## Validation boundary

[The contract](../../tests/tooltip.cpp) checks 50/51-ms timing, equal/empty/space
requests, same-batch replacement, passive hits, Tab, source/target removal, stale
teardown, clear/recreation, disabled completion, native frame pixels and clipped
overflow. Localized cases check catalog selection, complete grapheme prefixes,
full-target geometry, rejection rollback, growing bars and foreground stacking.
Fixtures are original synthetic assets. Preset/backend/install results are in
[historical slice log](../STATUS.md#historical-checks); these checks do not establish OS mouse injection,
readable typography in every language, audio or native interactive parity.
