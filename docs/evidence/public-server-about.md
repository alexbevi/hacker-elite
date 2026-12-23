# Public-server About page and acknowledgement handoff

The [pack view](../content/runtime.md#uplink-public-server-about) shares the
generated About page across onboarding and live connections.

## Native evidence

Read-only queries verified `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default, gcc, base `0x08048000`, 6,710 analyzed
functions and imported SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Saved revision `1792877132011:770c9b27:3` has no unsaved changes. Manager status
and instances responded. Doctor retains its known basename/path mismatch;
exact-path metadata/options/function queries verified the program and behavior.
No Ghidra mutation was made. The retail executable hash matches this identity.

| Native anchor | Address | Adopted observation |
| --- | --- | --- |
| `WorldGenerator::GenerateUplinkPublicAccessServer` | `0x08161640` | Generates Uplink/About us, exact body, next page 1 and OK. Generated world/computer creation is not imported. |
| `MessageScreenInterface::Create` | `0x080a5400` | Passive title/subtitle, passive 400x245 body at 50,120, 2000-ms reveal and 40x20 OK at 300,370. No mail-to-self control for this generated page. |
| `MessageScreenInterface::ReturnKeyPressed` | `0x080a5890` | Routes immediately to next page 1, independently of reveal completion. |
| `MessageScreenInterface::Click` | `0x080a59e0` | Parses the native internal control name and routes the same next page. Standalone uses a stable control ID and owned intent. |
| `RemoteInterfaceScreen::DrawMainTitle` | `0x080af550` | Clip at 80,60,350x25; MenuText, font 7, x and y+5+h/2 baseline. |
| `RemoteInterfaceScreen::DrawSubTitle` | `0x080af4a0` | Clip at 80,80,350x20; DefaultText, font 6, same baseline rule. |
| `EclRemoveButton` | `0x081790e0` | Clears matching highlight/click/edit state and removes matching animations before deleting a control. |
| `EclUpdateAllAnimations` | `0x08178a20` | Missing controls cannot receive retained animation callbacks. |
| `ScriptLibrary::Script32` | `0x0805fce0` | Generates a world before pickup audio and old-UI removal. Source-owned direct About navigation is a deliberate different boundary. |

The extracted About body matches the generator string byte for byte: 541 ASCII
bytes, including paragraph breaks and double spaces. `Uplink`, `About us` and
`OK`/its identical tooltip are also native values. These become five qualified
catalog entries. Translation fixtures exercise non-English rendering.
The body retains native text-button wrapping, x+10/y+10 baseline and 15-pixel line
step through the existing verified text renderer. Font roles reuse the pinned
7/8/12-point startup set; no new rasterizer or font family is introduced.

## Source and standalone mapping

[Frontend](../../src/app/frontend.cpp) prepares the About page before retiring
the loading screen. Queued input during loading cannot acknowledge the new
page. A failed handoff retains loading, feedback and the route back to login.
Opening world preparation has its own lifetime. Reloading the view never
invokes Script32 or starts another opening.

The source preloads all three menu images before showing About. Standalone
defers these reads to the [menu](public-server-menu.md), so missing art leaves
About available. On a [live connection](desktop-connection.md) the page
borrows Desktop controls and dialogs, preserves the HUD and omits the
onboarding exit. Pause gates Enter while the caption and pointer remain active.

The [welcome widget](../../packs/hacker-elite/src/ui/widgets/welcome.lua)
uses the native rectangles and timing above. [ViewCanvas](../../src/app/view_canvas.cpp)
prepares the whole body and keeps its baseline during grapheme-safe reveal.
Retiring the form removes its controls and prevents later dispatch.

## Checks and limits

The [runtime inventory](../runtime-inventory.md) links the action, onboarding
and connected checks. The [loading journey](../../tests/initial_loading.cpp)
also checks the acknowledgement boundary, partial and complete captions,
early dismissal and reentry. The obsolete `public-server-about-v1` feature
and `onboarding.public-server-about` behavior stay retired.

Synthetic fonts and software frames check standalone behavior. They cannot
establish retail raster parity, audible output or full language coverage.
