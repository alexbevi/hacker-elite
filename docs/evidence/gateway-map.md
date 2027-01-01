# Gateway selection map

The [pack view](../content/runtime.md#nearest-gateway) displays the selected
world coordinates and requests a gateway slot. The host owns
[checkpoint publication](gateway-publication.md).

## Native evidence

Read-only Ghidra queries used the [Linux x86 reference](../../UPLINK-ARCHITECTURE.md#binary-and-resource-identities)
at saved revision `1792877132011:770c9b27:3` with no unsaved changes.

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

[Lua](../../packs/hacker-elite/src/ui/screens/gateway_selection.lua) chooses
`worldmaplarge_defcon.tif` or `worldmaplarge.tif` from the configured
`--world-map defcon|original` setting. DEFCON is the default. The script owns
the integer projection, marker hit areas, city captions, named tooltip argument,
2000 ms reveal and choice actions. City order maps to the same slots in the
[world rule](../../packs/hacker-elite/src/game/world/gateway_locations.lua).

[PublicServerForm](../../src/app/public_server_form.cpp) resolves the points
once and prepares the map before [Frontend](../../src/app/frontend.cpp) releases
registration. A failed setup preserves the draft and registration form.
Closing the error retries preparation. Return to login discards the draft.
A replacement may reposition or omit controls but cannot change the stored
variant or physical location of a slot. The opening world receives the same
point used by the map after a successful write.

The source pre-scales through ManagedSurface. The [canvas](../../src/app/view_canvas.cpp)
uploads the decoded image and uses linear SDL texture sampling for the native textured-quad path.
ImageTexture keeps nearest sampling by default for existing callers; its scaled
draw accepts positive dimensions. A gradient pixel contract distinguishes both
samplers. Native GL_REPEAT edge addressing and its 0.375 projection offset are
not reproduced or pixel-verified. Marker/frame RGB, geometry and visible labels
are checked separately. Custom/localized labels/tooltips and help use validated
Unicode layout, fallback fonts and whole-grapheme reveal.

## Verification boundary

[Lua cases](../../tests/lua/ui/screens/gateway_selection_test.lua) exercise
city actions and a replacement pack. The [gateway contract](../../tests/gateway_selection.cpp)
uses synthetic images and disposable profiles. It checks
all 16 native marker positions, map variants/frame/marker pixels, city-label ink
outside marker bounds under a contrasting theme, hit edges, keyboard/passive
behavior, caption timing, selected custom replacement, rollback, cancellation,
CLI validation, resource-error retry and owned draft disposal. Optional retail
checks use original resources with disposable storage and save captures outside
Git.

Installed asset-probe checks identify Linux DEFCON as 259288 encoded bytes,
CRC32 e023534b, decoded 512x512 RGBA CRC32 25edcf0e. macOS original is 197068
encoded bytes, CRC32 9be3d644, decoded 256x256 RGBA CRC32 dad36599. These resource
checks do not establish macOS executable behavior. The optional contract accepts
`--retail ROOT` or `--retail-macos ROOT`; both use disposable profiles.
