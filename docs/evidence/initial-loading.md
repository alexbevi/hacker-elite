# New User entry and initial loading

New User starts the [initial sequence](../../packs/hacker-elite/src/ui/screens/initial_loading.lua).
The first status leads into [movement](loading-scene.md), [dialling](loading-dialler.md)
and the public server.

## Native evidence

Read-only Ghidra queries verified project `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default, gcc, base `0x08048000`, 6,710 analyzed
functions and imported SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Saved revision `1792877132011:770c9b27:3` has no unsaved changes. Manager status
and instances responded. Doctor retains its basename/path mismatch; exact-path
metadata/options/function queries verified identity/control flow. No mutation was made.

| Native anchor | Address | Adopted observation |
| --- | --- | --- |
| `LoginInterface::NewGameClick` | `0x080ec110` | Clears tooltip with one space, sets first-time option, runs screen 3, schedules script 30 after 2000 ms and conditionally requests music. Preferences/music remain deferred. |
| `FirstTimeLoadingInterface::Create` | `0x080e90f0` | Blank text button at width-370, height-30, size 370x20. All three mouse callbacks are null; no login art/logo is inherited. |
| `ScriptLibrary::Script30` | `0x0805cc30` | Reveals the connection caption over 1500 ms, then schedules script 31 after 1500 ms. |
| `GciTimerFunc` / `GciMainLoop` | `0x08176570` / `0x08176200` | Store tick+delay and dispatch strictly after the deadline, after queued input and before idle work. |
| `textbutton_draw` | `0x080554b0` | Clips, clears the control, calls text drawing, then adds hover/press border when applicable. |
| `text_draw(Button*, bool, bool)` | `0x08054f10` | Default text color, byte wrapping, x+10/y+10 baseline and 15-pixel line step under the control clip. |

The overloaded text_draw name was resolved by address, separating it from the
coordinate/string overload at `0x080555c0`. Native status wording is
`Establishing connection to UPLINK public access server...`.

Return-to-login wording/navigation is a standalone extension, not recovered
native UI. Destination preparation precedes screen replacement.

## Ownership and content contract

[Frontend](../../src/app/frontend.cpp) keeps login and its fields usable
until the [connection view](../content/runtime.md#connection-sequences) and its
renderer are ready. Lua schedules the 2000 ms wait, the
`onboarding.loading.connecting` caption and 1500 ms reveal. The host validates
the scoped catalog selection, glyphs and layout before publication.

There is one owned timer, no global callback registry. Strict elapsed comparison
does not fire at equality. Each update advances at most one timer; late frames
start a new reveal/wait at actual dispatch, without catch-up/backdating. Unsigned
elapsed guards handle uint32 wrap for durations/observation gaps below 2^31 ms.
The wait ceiling leaves room for strict dispatch within that range. Owner
cancellation and destruction cannot call into a replacement screen.

The [loading controls](../content/runtime.md#loading-controls) select the
standalone Return button and map input independently of scene timers.
The [entry](../content/runtime.md#sequence-exits) maps completion to About
and Return to Login. A failed diagram or dialler leaves Return available.
Neither Return nor scene entry writes a profile. Frontend records the New
User startup preference after installing the view.

## Rendering and continuation boundary

The view clears the themed background and draws no login logo, fields or images.
The [connection widget](../../packs/hacker-elite/src/ui/widgets/connection.lua)
places the blank label at 654,738 with size 370×20. Reference English uses
that rectangle with native wrapping, baseline and clipping. Measured captions
use the 1004×20 footer at 10,738. The [panel](../../src/ui/sequence_panel.cpp)
reveals whole graphemes and validates layout before publication.
Return uses native-style default-button drawing. The existing source-derived
gradient cache moved to [ButtonBackgrounds](../../src/ui/button_background.h),
shared with message boxes without changing sampling; its source notice remains.

The first caption stays visible through the diagram and dialling. The
acknowledgement replaces it before the handoff to About.

## Checks and limits

The [initial loading contract](../../tests/initial_loading.cpp) drives the
frontend with queued SDL releases. It checks blank and revealed captions,
geometry, timer equality and rollover, Return, cancellation, fresh login
controls, failed preparation and profile preservation. A replacement moves
the label in English and French, then submits an out-of-bounds caption.
The previous label survives without committing the new scene or handoff.
A replacement entry redirects completion to Membership and Return to About.
A queued Enter then opens the menu. A direct jump to registration fails
without consuming the pending timer. Synthetic rendering does not establish
native interactive parity or whole-language typography.
