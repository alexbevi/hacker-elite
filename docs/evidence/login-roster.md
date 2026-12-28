# Ordered roster and selected agent rule

The [login view](../content/runtime.md#login-screen) supplies the row rectangle,
stride, style, tooltip, action and reveal pace. A click passes the row position to
the view. Profile names, contents and paths stay private to the host.

## Native and source evidence

Read-only queries verified `/Users/alex/Uplink.gpr`, `/Linux/uplink.bin.x86`,
`x86:LE:32:default`, gcc, base `0x08048000`, 6,710 analyzed functions and imported
SHA-256 `ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Saved revision `1792877132011:770c9b27:3` had no unsaved changes. Manager
status/instances responded; doctor retains its basename/path mismatch. Exact-path
MCP queries succeeded. No Ghidra mutation was made.

| Native anchor | Address | Contract |
| --- | --- | --- |
| `LoginInterface::CreateExistingGames` | `0x080eb560` | Takes listing order, registers `username N`, scaled x=35/y=300/width=170, height 15 and 18-pixel vertical steps. Tooltip is Log in as this Agent. |
| `LoginInterface::UserNameClick` | `0x080ea9a0` | Reads the current row caption; requests Name and PASSWORD reveals without explicitly forcing editable focus. |
| `textbutton_draw` | `0x080554b0` | Clips to the row, clears Background, draws ordinary text and adds TextBorder when highlighted/pressed. |

The 1024x768 canvas therefore uses x=56, y=480 and width=272. Reference ASCII
uses small-font native wrapping, x+10/y+10 baselines and 15-pixel lines. There is
no new scrolling, sorting, deduplication or empty-name filter. The existing
[caption mechanism evidence](field-captions.md) supplies timing, keyboard edits,
Proceed snapshots, removal and cancellation. Selection does not load a profile,
validate credentials or bypass the existing Proceed rule.

## Directory and text boundary

Live `--login` accepts one `--profiles ACTIVE_DIRECTORY`; its path is made absolute
before use. Without it, the roster is empty and no default HOME/asset directory
is scanned or created. Static previews reject this option. The application calls
ProfileDirectory for one owned snapshot and retains the directory service for
later refresh. The service reads only names, never profile contents.

[LoginRoster](../../src/ui/login_roster.h) retains each owned filename separately
from its displayed name and numeric control ID. Duplicates/empty names stay in
order. All rows prepare before registration. UTF-8, NUL, glyph/height and coordinate
validation fail explicitly; no byte replacement, normalization, transliteration
or selective omission is added. Legacy non-UTF-8 names need a future explicit
conversion path. The existing probe preserves their raw bytes independently.
Field-entry restrictions still apply when a rule requests animation.

Scan or text preparation failure clears rows and shows authored
`ui.roster.failed.title`/`.body`, with no partial snapshot. Existing fields and
accepted animation are untouched. A later valid refresh can restore rows.
Refresh checks control identity before removing rows. Destruction removes
owned rows and cancels the accepted field guard. Retained callbacks hold weak
state and button identity, so refresh cannot redirect an old callback by index.
Fonts, content, controls, messages and input outlive the roster; the renderer/font
set outlive its view cache. Rows draw before message boxes and restore clipping.

Reference ASCII preserves native text-button drawing. Other text uses the
existing measured one-line shaping and clipping, with RTL start alignment and an
explicit configured fallback chain. The default 15-pixel row can reject taller
fonts. Synthetic aliases prove geometry/cluster handling, not readable typography
or complete language coverage.

## Content contract

The [base view](../../packs/hacker-elite/src/ui/screens/login.lua) selects
`PASSWORD` and 50 ms per grapheme. [LoginRoster](../../src/ui/login_roster.cpp)
resolves the live caption and retains the guard only after the command and
both fields validate. Invalid requests preserve earlier work and show the
catalog action error. The retired `login-roster-v1` feature and
`login.select-agent` target remain unavailable.

## Presentation/input and smoke checks

SDL event conversion can yield coordinates outside the rendering area, as stated
in the official [conversion guidance](https://wiki.libsdl.org/SDL3/SDL_ConvertEventToRenderCoordinates).
For enabled logical presentation, input uses the reported
[logical dimensions](https://wiki.libsdl.org/SDL3/SDL_GetRenderLogicalPresentation)
as its canvas boundary with the application's default viewport/scale. This does
not establish arbitrary custom viewport clipping. Letterbox-bar clicks cannot
select invisible rows beyond
it. Outside release still clears pressed state, and outside motion clears hover/
tooltip state. Native inclusive button edges remain inside that canvas. The
pinned SDL 3.4.18 header confirms these APIs; no dependency change is needed.

## Checks and limits

[Owner checks](../../tests/login_roster.cpp) cover row preparation, selection,
refresh, clipping and stale callbacks. The [screen journey](../../tests/lua/scenarios/login.lua)
checks the visible prefix at Proceed, custom timing and filler, suppression
and rejection after refresh. [Process tests](../../tests/login_roster.py)
cover opaque profiles, rejection of retired features and diagnostic privacy.

No check establishes native interactive parity, OS input injection, native save
validation, retirement, readable Arabic typography or arbitrary legacy encodings.
Other-platform execution and minimum-toolchain results remain separate CI work.
