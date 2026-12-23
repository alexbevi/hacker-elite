# Gateway explanation

The explanation opens after gateway selection or restore of that checkpoint.
Done or Enter requests the [connection sequence](gateway-connection.md).
The page does not charge the player, start audio or advance the save.

## Native evidence

Read-only Ghidra queries used the [Linux x86 reference](../../UPLINK-ARCHITECTURE.md#binary-and-resource-identities)
at saved revision `1792877132011:770c9b27:3` with no unsaved changes.

| Anchor | Address | Recovered contract |
| --- | --- | --- |
| `WorldGenerator::GenerateUplinkPublicAccessServer` | `0x08161640` | Page 5 has Uplink Registration/Your Gateway computer headings, the complete allocation/risk/rent description and Done. Its body concatenates native strings around integer 300; this is descriptive text here. |
| `DialogScreenInterface::Create` | `0x08097a80` | Widget type 2 is immediate passive text; type 8 has ordinary button drawing and ScriptButtonClick. |
| `DialogScreenInterface::ReturnKeyPressed` | `0x080985d0` | Resolves the configured Done widget/control and invokes MouseUp directly. |
| `DialogScreenInterface::EscapeKeyPressed` | `0x08098380` | No route without a configured Escape widget; the generator configures Return only. |
| `DialogScreenInterface::ScriptButtonClick` | `0x08098820` | Runs Script34 before switching to page 6. M8b7 must preserve that order. |
| `ScriptLibrary::Script32` | `0x0805fce0` | Removes local/key/link/lock art and calls MainMenu::Remove; start_target remains. |
| `MainMenu::Remove` / `FirstTimeLoadingInterface::Remove` | `0x080ec2b0` / `0x080e90c0` | Removes/deletes the active loading interface; that Remove only drops its status caption. |

The reconstructed body matches the native generator's strings plus `300` exactly:
601 ASCII bytes, SHA-256
`88668083cc1d93727cf8a72d19f2d0813830535fad096a4b5d05e9388f85d8fa`.
Paragraph breaks and double spaces are preserved. There is no caption timer.
The [membership evidence](public-server-membership.md) establishes shared native
heading/text rendering. The [scene evidence](loading-scene.md) establishes server
movement/bitmap rendering before Script32.

Fixed geometry is title 80,60,350x25; subtitle 80,80,350x20; body 100,130,380x270;
Done 270,380,100x20; server art 490,320,100x100. The original dialog uses
Done/Click here when finished and binds Return to the same callback. Reference
English reuses native wrapping, body baseline x+10/y+10 and 15-pixel line spacing.
Custom/localized text uses measured Unicode layout and fallback fonts.

## Source and standalone mapping

The standalone gateway explanation restores the server image. This does not
establish native art persistence across earlier public-server pages.

Standalone decodes only artwork requested by the current explanation. Future
connection artwork loads at its own consumer. No source Interface hierarchy,
Common services, controller autosave/session work, native code-card check or world
creation is imported. The direct map-to-page-5 route follows the source engine.

The [Lua screen](../../packs/hacker-elite/src/ui/screens/gateway_explanation.lua)
chooses the server TIFF, immediate labels, positions, tooltip and Done action.
The [shared form](../../src/app/public_server_form.cpp) prepares the text and
uploads the texture before replacing the map. It uses clipped opaque drawing
with 0.85 alpha. Both inspected retail resource variants supply
`graphics/start/publicaccessserver.tif` at 100x100, decoded RGBA CRC32
`ceca3ec2`. This identifies the resource only.

[Frontend](../../src/app/frontend.cpp) keeps the published choice locked on the
map if the explanation fails. Yes retries preparation after the event without
writing the profile again. No returns to login. On restore, the login screen
stays active until preparation and a second checkpoint identity check succeed.
A missing connection asset leaves the explanation usable. Return clears the
in-memory onboarding state after preparing login and keeps the saved choice.
See the [view contract](../content/runtime.md#gateway-explanation) for replacement
and reload.

## Verification boundary

The [explanation contract](../../tests/gateway_explanation.py) uses synthetic
assets and disposable storage. It checks the body hash, geometry, translated
text, keyboard activation, rollback, reload and checkpoint handoff.
The [restore contract](../../tests/login_restore.cpp) also follows a saved
choice through connection into a session.

The native run exposed a test assumption about window alpha, not a drawing failure:
Metal readback is ARGB8888 with source alpha 216 after setAlpha(0.85); the software
window's RGB-only surface reports 255. Both retain RGB 180,90,30 with no blending.
The contract now checks alpha according to the returned target format. This follows
[SDL's NONE blend definition](https://wiki.libsdl.org/SDL3/SDL_BlendMode), which copies
source RGBA, and the pinned Metal/software readback implementations. The renderer
is unchanged.
