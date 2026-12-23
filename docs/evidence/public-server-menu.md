# Public-server menu

The [pack menu](../content/runtime.md#uplink-public-server-menu) serves
onboarding and live connections to the Uplink public server.

## Native evidence

Read-only Ghidra queries used the [Linux x86 reference](../../UPLINK-ARCHITECTURE.md#binary-and-resource-identities)
at saved revision `1792877132011:770c9b27:3` with no unsaved changes.

| Native anchor | Address | Observation |
| --- | --- | --- |
| `WorldGenerator::GenerateUplinkPublicAccessServer` | `0x08161640` | Page 1 is Uplink/Public server Main Menu. About Us opens 0; Register as an Agent opens 2. Both have security 10. Exact captions/tooltips become catalogs. |
| `MenuScreenInterface::Create` | `0x080a4830` | Accessible options get normal/highlight/pressed art and shared icon/label destination. Two rows start together and arrive over 500/1000 ms. Headings reuse remote title/subtitle callbacks. |
| `MenuScreenInterface::DrawMenuOption` | `0x080a5170` | MenuText, font 7, x/y+20 text drawing, with no hover/press color change or border. |
| `MenuScreenInterface::ClickMenuScreenOption` | `0x080a5060` | Resolves the internal next-page value and calls RunScreen. Standalone uses semantic actions and owned destination requests. |
| `EclRegisterMovement`, five/six arguments | `0x081788e0` / `0x08178870` | Type 1 movement preserves dimensions and delegates to animation registration. |
| `EclUpdateAllAnimations` | `0x08178a20` | Float-rate interpolation, destination snap at duration equality, cancellation when a control disappears. |

Create disassembly confirms the 1000/count conversion uses truncation before
successive duration accumulation. For two rows these are exactly 500 and 1000 ms.
The shared [movement evidence](loading-scene.md) records x87 truncation of signed
displacement before origin addition. Menu uses the same interpolation and scoped,
wrap-safe millisecond clock. Tests use supplied times, not a native runtime trace.

For row i=0/1, icon starts at -350,120+30i,16x16 and label at
-300,115+30i,300x32. Destinations are 100,130+30i and 140,125+30i. Both icon and
label invoke the same option immediately on release. The source page has no
Enter/keypad Enter/Escape action on the menu; onboarding adds a separate Return control.
Other computer menus, inaccessible options and security filtering are outside this slice.

## Source and standalone mapping

Both menu icons share the three read-only images. Metadata alpha is 0.85;
drawing uses opaque RGB and the control clip. Controls with a negative top-left
are suppressed. Reference menu labels are unclipped; Unicode labels use measured
regions.

[ViewCanvas](../../src/app/view_canvas.cpp) prepares all three textures
before publication. Onboarding and Desktop each retain their own accepted
menu textures for the current renderer. Returning to login releases the
onboarding cache. Failed reloads keep the previous textures, controls and
movement. The old `public-server-menu-v1` API stays retired.

## Checks and limits

The [connected journey](../../tests/lua/scenarios/public_server.lua) checks
the native rows, float truncation, arrival times, icon and label actions,
reload during movement and a missing image followed by retry.
The [menu contract](../../tests/public_server_menu.cpp) checks the three
bitmap states, clock wrap, disabled movement, localization, rejected
candidates, onboarding exit and cache lifetime. [Membership](public-server-membership.md)
checks menu reentry while the graphics directory is unavailable.

These checks use synthetic assets and supplied times. They cannot establish
retail raster or timing parity.

## Additional native disassembly

MenuScreenInterface::Create uses x87 truncation before FISTP at
0x080a49d9 through 0x080a49fe. Movement displacement likewise truncates before
origin addition at 0x08178da7 through 0x08178dc5. The decompiler's ROUND spelling
does not establish nearest rounding.
