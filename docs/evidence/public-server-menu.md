# Public-server menu

L1c2 retires this historical provider API. [C++ menu ownership](cpp-public-server-menu.md)
records the current controller, catalogs, movement and compatibility.

M8b2 replaces the About page's pending destination with two moving public-server
options. About navigation works. Membership remains M8b3 and reports its pending
destination explicitly. No profile, world/session, preference or audio work is added.

## Native evidence

Read-only manager status/instances and exact MCP project/program queries verified
`/Users/alex/Uplink.gpr`, `/Linux/uplink.bin.x86`, x86:LE:32:default, gcc, base
`0x08048000`, 6710 functions and analyzed state. Imported SHA-256 is
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Saved revision `1792877132011:770c9b27:3` has no unsaved changes. Doctor retains its
known basename/path mismatch; exact-path metadata, options and decompilation worked.
No Ghidra mutation was made.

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
Enter/keypad Enter/Escape action on the menu; engine Return remains its extension.
Other computer menus, inaccessible options and security filtering are outside this slice.

## Source and standalone mapping

The [six-file source record](../source-revisions/2026-11-03-public-server-menu.json)
compares native-facing layout, images, drawing/dispatch and MainMenu lifetime at
clean inspected HEAD `46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e` with the preserved
original inventory. The three read-only images are shared by both icons. Alpha is
prepared at 0.85, while drawing uses opaque RGB and the control clip, as in the
source's default image path. The source manager suppresses drawing while a
control's top-left is negative; standalone retains that boundary. Reference menu
labels draw unclipped; custom/localized labels use measured Unicode regions.

[PublicServerMenu](../../src/ui/public_server_menu.h) owns controls, movements,
selected VM and tooltip/dialog work. Images load only when selected presentation
requests them; unused menu modules do not execute during login. The candidate
model and initial textures prepare before About replacement. Failures retain
About with common feedback and Return. Removing either page cancels its work;
reentry creates fresh About reveal or menu movement. Input callbacks finish before
replacement. Start intents are consumed on a later event/update pass, bounding redirects
without recursive construction. No source Interface hierarchy or World is imported.

About/menu share [RemoteText](../../src/ui/remote_text.h) preparation and rendering.
The extraction preserves About's reference/Unicode behavior. C++ owns fixed
two-row presentation; selected default Lua owns text IDs, durations and action
policy. The default `activate` maps `about` to About and `register` to membership.
Custom providers use the same catalog scoping, activation and staged-effect path.
One successful explicit nil publishes a page, destination or scoped message.
Errors discard candidates, stop VM/movement and retain accepted controls without
default fallback. Owner cancellation suppresses pending intents.

Base `0.12.0`/runtime v12 add `public-server-menu-v1`, a behavior/script, five native
catalog entries and authored membership feedback. Prior temporary menu feedback
is removed. Lua/numeric patches, script API 1 and dependency/toolchain pins stay
fixed. No persistent schema is added. The
[pack guide](../CONTENT_PACKS.md#implemented-m8b2-public-server-menu) defines the API.

## Checks and limits

The menu contract covers native captions/tooltips/geometry, concurrent and wrapped
movement, fractional truncation, keyboard suppression, icon/label routing,
bitmap state pixels, cancellation, fresh page replacement and Return during
movement. Custom cases cover French/pseudo catalogs, retained source/VM state,
suppression, scoped messages, start requests, result/budget/host/metadata failures,
layout/glyph/tooltip rejection and staged rollback. Missing/corrupt images cannot
publish a partial menu. The app driver checks lazy module/art access during login.
Loading and About controller checks now reach the real menu, reenter About and
report pending membership. Disposable profile bytes and retirement stay unchanged.

Installed/runtime results are recorded in [historical slice log](../STATUS.md#historical-checks).
These checks do not establish original-executable raster/timing or audible parity,
whole-language typography, membership/registration completion, world generation,
persistence or other-platform execution. Retail assets/captures remain outside Git.
