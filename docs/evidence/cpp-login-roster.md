# C++ roster selection

L1b3 moves login.select-agent into [LoginRoster](../../src/ui/login_roster.cpp)
and retires login-roster-v1, its Lua module and the custom roster example.
Discovery stays read-only. Selecting a row animates fields without opening or
decoding its profile, authenticating or changing game state.

## Native and source evidence

Fresh read-only MCP queries verify project Uplink, exact `/Linux/uplink.bin.x86`,
x86:LE:32:default/gcc, base 0x08048000, 6710 functions and 33 memory blocks.
Program Information reports analyzed=true and executable SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`, matching
the disk binary. PID 9614 holds `/Users/alex/Uplink.rep` databases. Manager status
and instances identify the live instance; doctor retains its known basename/
qualified-program mismatch. Exact-path MCP reads succeed.

| Re-read anchor | Contract used here |
| --- | --- |
| LoginInterface::CreateExistingGames 0x080eb560 | Preserves valid listing order, registers username N with scaled x=35/y=300/width=170, height 15 and step 18, tooltip Log in as this Agent and UserNameClick. |
| LoginInterface::UserNameClick 0x080ea9a0 | Passes the current row caption to userid_name and PASSWORD to userid_code through the default caption-change overload. No profile read or explicit focus change. |
| EclRegisterCaptionChange 0x08178780 | Default duration is target byte length times 0x32 milliseconds. |
| LoginInterface::CodeButtonDraw 0x080eabc0 | Draws one asterisk per caption byte; PASSWORD is masked filler, never displayed prose. |
| textbutton_draw 0x080554b0 | Clips to the row, clears its background, draws text and adds TextBorder when hovered/pressed. |

Reads retain saved revision 1792877132011:770c9b27:3, unsaved=false. No annotation,
repair or native execution is performed. [The source comparison](../source-revisions/2026-11-06-cpp-login-roster.json)
confirms unchanged login/button/text inputs since the earlier roster recovery.
Source HEAD/status and all 153 captured source hashes remain unchanged. The
original inventory is preserved and no ScummVM code is imported.
[Earlier evidence](login-roster.md) records the retired API and directory adapters.

## Ownership and compatibility

LoginRoster takes CatalogSet without a ContentSet, provider or VM. Selection
uses the live Button caption and the existing guarded two-field animation at
50 ms per grapheme. The Unicode adapter preserves complete graphemes instead of
native bytes. PASSWORD remains a fixed eight-character C++ token because Code
masks it; translating it would change the mask length. It is not a credential.
Player-visible labels, login.roster.agent-tooltip and ui.roster/ui.action failure
messages still use base-qualified catalog IDs and normal translation selection.

Ordered filename/display-name snapshots, duplicate/empty rows, geometry,
clipping and glyph validation retain their C++ owners. Refresh preserves an
accepted animation. Failed selection preserves it too, disables later selection
and shows fixed failure text. Technical detail and private names stay out of
automatic logs and feedback. Cancel/destruction stops animation and removes only
owned rows; stale owners cannot remove their replacements.

The animate_fields/show_message roster hosts and Lua interception tests are
removed. Packs cannot suppress selection, rewrite its fields/pace or insert a
message. Old capability requirements and replacements of the missing target
reject explicitly. CMake removes the example's install-only license rule as well
as its source files, so an empty retired pack is not installed.

Base 0.62.0/runtime org.hackerelite.lua-5.5.1.v62 version this removal, leaving
37 behaviors/modules. Catalog-only changes still preserve gameplay identity.
An independently created v61 generation-1 session rejects as gameplay-mismatch;
its fixture bytes and nanosecond mtimes remain unchanged. There is no converter
or saved schema/wire change.

## Checks and limits

[The roster contract](../../tests/login_roster.cpp) retains row geometry/order,
empty/duplicate rows, tooltip/editability, rendered text/hover/clipping, queued
selection, masking, modal blocking, Unicode/RTL, letterbox and refresh failure
checks. It directly checks current-caption selection, catalog-preparation
failure, replacement ownership, accepted-animation retention on refresh/error,
disabled failed selection and cancel/destruction. Removed-API tests check both
feature and target rejection.

[Application checks](../../tests/login_roster.py) cover opaque profile bytes,
missing directory/localized feedback, invalid options, removed API rejection and
private unrenderable-name diagnostics. The filename uses U+E000 because macOS
rejects U+10FFFF at the filesystem boundary before the application can read it.
The in-memory contract can still check U+10FFFF glyph rejection.

[historical slice log](../STATUS.md#historical-checks) records exact commands, terminal results and installed
input comparisons. Cocoa/Metal checks use synthetic assets; they do not prove
native interactive/full-retail parity. Linux/GCC, Windows/MSVC and hosted CI are
configured but not executed for this slice. Physical input/audio, full localized
journeys and recurring custom gameplay/save/reload remain separate gates.
