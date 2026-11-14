# Ordered roster and selected agent rule

L1b3 retires this historical UI API and example. [C++ roster selection](cpp-login-roster.md)
records the current owner, fixed masked filler, catalogs and compatibility.

M7a2b connects read-only discovery to live rows and a selected Lua rule. Profiles
remain opaque. Loading/retirement are later M7 work; clicking a row only requests
Name/Code caption animation or a custom message.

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

[Source review](../source-revisions/2026-11-03-login-roster.json) compares login,
manager and text drawing inputs with the initial inventory. ScummVM profile codecs,
retirement and its flat SaveFileManager namespace are not imported here.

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
Refresh preserves the selected VM and its transient state. It removes previous
owned controls, with identity checks that preserve newer owners. Destruction
removes rows and cancels its accepted field guard. Retained callbacks hold weak
state and button identity, so refresh cannot redirect an old callback by index.
Fonts, content, controls, messages and input outlive the roster; the renderer/font
set outlive its view cache. Rows draw before message boxes and restore clipping.

Reference ASCII preserves native text-button drawing. Other text uses the
existing measured one-line shaping and clipping, with RTL start alignment and an
explicit configured fallback chain. The fixed 15-pixel row can reject taller
fonts. Synthetic aliases prove geometry/cluster handling, not readable typography
or complete language coverage.

## Content contract

Base `0.5.0` adds `org.hackerelite.base:login.select-agent`, required feature
`login-roster-v1`, export `select(name: string) -> nil` and null state schema.
The former `scripts/login_select_agent.lua` rule
requests Name, PASSWORD and 50 ms per grapheme. These choices live in Lua.
Native ASCII still uses byte-equivalent pacing; Unicode is a grapheme extension.
A single game-owned instance is created through ContentSet even for an empty
roster. It receives only the clicked row's current Name, never Code or paths.

The host exposes only:

| Operation | Result and effect |
| --- | --- |
| `animate_fields(name: string, code: string, pace: integer)` | Nil; stages one checked Name/Code animation pair. |
| `show_message(title_id: string, body_id: string)` | Nil; stages a plain catalog message in the provider/direct-dependency scope. |

Each call stages zero or one effect and must return one explicit nil. Successful
return publishes through LoginInput or MessageBox. Zero requests suppress the
action; type/scope/budget/script/field-validation failures discard the new effect
and disable the context with fixed `ui.action.failed.title`/`.body`. No default
provider runs. Cancellation has no error dialog. Earlier accepted animation can
finish through a suppressed or failed later call; screen/owner cancellation
still stops it. Module/feature/ABI errors fail before row binding.

Automatic logs identify the provider and omit technical detail, since a Lua
error can echo Name. `takeError` transfers that owned detail once to an explicit
caller. Existing boxes are preserved. Interactive runtime failures leave login
usable; smoke reports status 1 after its ordinary close lifecycle.

The installed English/French example, retired in L1b3,
shows its own message first, then requests a CUSTOM Code and 30-ms pace after
another selection. Its counter is transient and survives a row refresh. It has
no retail assets or persistent schema. Existing help/Exit examples and fixtures
now pin base `0.5.0`; external exact older dependencies require updating.

Runtime contract advances to `org.hackerelite.lua-5.5.1.v5`. Lua release/numeric
patches and script API 1 are unchanged. Declarations/scripts/features/version and
the runtime tag change gameplay fingerprints; catalog-only changes remain outside
that identity. No save format is introduced.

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

Live smoke waits for help, clicks the first row when present, waits for its field
animation/message presentation, then exercises Exit. Suppressed/message actions
can keep the app open until the existing window-close smoke path. Data and script
failures produce a nonzero smoke status without logging Name. Static/shell smoke
keeps its prior path.

## Checks and limits

[Owner/rendering checks](../../tests/login_roster.cpp) cover recovered Lua choices,
row geometry/order/duplicates/empty names, mouse blocking, clipping/borders,
refresh, retained VM state, frozen scripts, cancellation and stale owners. Custom
requests are checked separately from default Name/PASSWORD/50 behavior. Failures
cover scan/UTF-8/glyph preparation, module/feature errors, staging rollback,
wrong result/field/pace, duplicate requests, namespace denial and budgets. Existing
accepted work survives later suppression/failure. RTL geometry uses an explicitly
supplied synthetic Arabic-capable fallback; missing glyphs still fail explicitly.
[Application checks](../../tests/login_roster.py) cover seven actual processes,
read-only opaque profiles, custom Lua/text, diagnostic privacy, pseudo failure
feedback and option restrictions. Executed presets and installed checks are in
[historical slice log](../STATUS.md#historical-checks).

No check establishes native interactive parity, OS input injection, native save
validation, retirement, readable Arabic typography or arbitrary legacy encodings.
Other-platform execution and minimum-toolchain results remain separate CI work.
