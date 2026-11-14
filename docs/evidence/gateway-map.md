# Gateway selection map

L1c5 retires the historical UI provider. [C++ gateway selection](cpp-gateway-selection.md)
records current ownership and the retained world-coordinate API.

M8b5a opens the selected map page after registration. It presents both native
coordinate tables, white markers/city labels and the 2000-ms help reveal. Marker
clicks emit checked selection intents. The source's write-before-choice boundary
remains M8b5b; this slice reports pending persistence and creates no profile or
committed choice. It does not mutate a native world or enter connection pages.

[M8b5b](gateway-publication.md) subsequently adds checked standalone publication
and one-time choice. This record describes the earlier presentation checkpoint.

## Native evidence

Read-only manager status/instances and exact-path MCP queries verified project
`/Users/alex/Uplink.gpr`, program `/Linux/uplink.bin.x86`, x86:LE:32:default, gcc,
base `0x08048000`, analyzed state and 6710 functions. Imported SHA-256 is
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Saved revision `1792877132011:770c9b27:3` has no unsaved changes. Doctor retains
the known basename/path mismatch; exact-path metadata/options/decompilation work.
The responding manager PID holds files under /Users/alex/Uplink.rep, confirming
the project location as well as its name. No Ghidra mutation was made.

| Anchor | Address | Observation |
| --- | --- | --- |
| `NearestGatewayScreenInterface::Create` | `0x080a5cf0` | Title, black rectangle, map, eight markers and passive help register in that order. Map width is screen width minus 46; help reveals over 2000 ms. |
| `NearestGatewayScreenInterface::DrawLocation` | `0x080a6440` | White 7x7 square in every pointer state; default small-font white city label at x-10/y+20, outside the marker scissor. |
| `imagebutton_drawtextured` / `opengl_initialise` | `0x08055690` / `0x08051970` | Upload RGB, draw a full textured quad and use GL_LINEAR for minification/magnification. |
| `NearestGatewayScreenInterface::DrawMainMap` | `0x080a63a0` | Opaque textured map and RGB(81,138,215) frame. |
| `NearestGatewayScreenInterface::DrawBlack` | `0x080a65e0` | Background clear behind the map at 470,280,140x140. |
| `NearestGatewayScreenInterface::ClickLocation` | `0x080a61c0` | Resolve chosen table/index, set player's local host physical location, then run the generic screen's configured next page. No native profile write occurs here. |

Create disassembly uses FILD/FDIV/FMUL, a truncating x87 control word and FISTP.
It does not round each division/product to binary32 as the decompiler suggests.
Float constants at `0x0819a0a0` are 594,595,316,315. Tables at `0x0818fc00` and
`0x0818fc80` contain eight 16-byte name/country/x/y entries each. Raw bytes and
name use sites confirm these values, in native order:

| City | Original point | DEFCON point | Original screen point | DEFCON screen point |
| --- | --- | --- | --- | --- |
| London | 282,69 | 295,75 | 487,163 | 508,173 |
| Tokyo | 514,104 | 527,103 | 869,221 | 890,219 |
| Los Angeles | 91,125 | 99,106 | 172,255 | 186,224 |
| New York | 171,98 | 175,94 | 304,211 | 311,204 |
| Chicago | 138,88 | 151,91 | 250,194 | 271,199 |
| Moscow | 331,70 | 356,65 | 567,165 | 609,157 |
| Hong Kong | 485,133 | 483,126 | 821,269 | 818,257 |
| Sydney | 547,244 | 545,226 | 923,452 | 920,422 |

The fixed 1024x768 canvas gives map 23,50,978x519 and help 50,589,400x70.
Nonnegative integer rational projection produces every verified screen point
without relying on Windows long-double precision. Other canvas sizes and exact
ratio boundaries outside these recovered points are not native parity claims.
Return/keypad Enter/Escape have no map action. Markers retain native release-
position routing and inclusive right/bottom hit edges; the drawn label does not
expand that region. Click audio remains M10.

## Source and standalone mapping

The [source record](../source-revisions/2026-11-03-gateway-map.json) compares map,
profile, controller, drawing and test inputs with the original inventory. The
source loads/scales the map before replacing registration. It writes an owned
onboarding profile before MainMenu commits the gateway choice; write errors
retain the registration and map. That file publication and the subsequent
explanation/connection handoff remain unfinished, not implicit success here.

[NearestGateway](../../src/ui/nearest_gateway.h) owns the selected scoped VM,
prepared text/locations, caption, controls and decoded CPU image. Its view owns
the uploaded texture. Frontend prepares both before discarding registration.
On failure the accepted draft and form survive; closing feedback retries that
destination, and Return discards the draft. Failure diagnostics identify the
provider without entered text or credentials. A failed selected provider never
calls the default rule.

The historical default gateway_selection.lua owns
the city order, two coordinate tables, catalog IDs, duration and click policy.
C++ supplies the fixed canvas/projection, checked scoped lookup/formatting,
resource selection/decoding/scaling, drawing and staged request integrity. The
[pack guide](../CONTENT_PACKS.md#implemented-m8b5a-gateway-map) specifies hosts,
replacement rules and the current persistence boundary. Requests carry a stable
index/map variant; custom marker coordinates describe their display position.
They do not establish a new persisted physical-location schema.

`--world-map defcon|original` is explicit live configuration, defaulting to DEFCON
like the source. It selects graphics/worldmaplarge_defcon.tif or
worldmaplarge.tif through normal retail precedence. Nothing is auto-created or
persisted for this setting. Start may suppress the page without requiring map
assets. A presented map and all declared locations prepare before publication;
location slots may be a custom subset. Presentation is start-only.

The source pre-scales through ManagedSurface. Standalone retains the decoded
image and selects linear SDL texture sampling for the native textured-quad path.
ImageTexture keeps nearest sampling by default for existing callers; its scaled
draw accepts positive dimensions. A gradient pixel contract distinguishes both
samplers. Native GL_REPEAT edge addressing and its 0.375 projection offset are
not reproduced or pixel-verified. Marker/frame RGB, geometry and visible labels
are checked separately. Custom/localized labels/tooltips and help use validated
Unicode layout, fallback fonts and whole-grapheme reveal.

## Verification boundary

The gateway contract uses synthetic images and disposable profiles. It checks
all 16 native marker positions, map variants/frame/marker pixels, city-label ink
outside marker bounds under a contrasting theme, hit edges, keyboard/passive
behavior, caption timing, selected custom replacement, rollback, cancellation,
CLI validation, resource-error retry and owned draft disposal. Optional retail
checks use original resources with disposable storage and save captures outside
Git. [historical slice log](../STATUS.md#historical-checks) records executed configurations, checks and remaining platform,
rendering, audio, language and persistence limits.

Installed asset-probe checks identify Linux DEFCON as 259288 encoded bytes,
CRC32 e023534b, decoded 512x512 RGBA CRC32 25edcf0e. macOS original is 197068
encoded bytes, CRC32 9be3d644, decoded 256x256 RGBA CRC32 dad36599. These resource
checks do not establish macOS executable behavior. The optional contract accepts
`--retail ROOT` or `--retail-macos ROOT`; both use disposable profiles.
