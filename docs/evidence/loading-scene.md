# Initial connection diagrams and movement

Historical implementation record: L1c8 [moves this flow into C++](cpp-initial-loading.md)
and retires the UI Lua API. Versioned contracts below describe the earlier slice.

M8a3 extends selected New User loading through the local computer/key and arriving
server/lock with their links and movement. It holds after movement, before the
dialler. No preference, profile, world/session or audio service is added.

## Identity and recovered behavior

Read-only MCP queries verified `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default, gcc, base `0x08048000`, 6,710 analyzed
functions and imported SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Saved revision `1792877132011:770c9b27:3` has no unsaved changes. Manager status
and instances responded; doctor retains its known basename/path mismatch. No
Ghidra changes were made. The original resource executable hash matches.

| Native anchor | Address | Adopted contract |
| --- | --- | --- |
| `ScriptLibrary::Script30` | `0x0805cc30` | Caption plus a 1500-ms timer for Script31. |
| `ScriptLibrary::Script31` | `0x080609d0` | First missing-local branch creates computer/key/link and schedules 800 ms. Next missing-target branch creates server/lock/link, moves them over 500 ms and schedules 800 ms before dialling. |
| `ScriptLibrary::DrawConnection` | `0x08061560` | Control scissor, RGB 0.3/0.5/1, line width 2. Height 4 selects horizontal before vertical/diagonal cases. |
| `button_assignbitmap` | `0x08053020` | Theme/resource lookup, TIFF load, alpha 0.85, standard image and image draw function. |
| `imagebutton_draw` | `0x08055b00` | Control scissor, selected available image and ordinary Image::Draw, no caption. |
| `EclRegisterMovement`, five arguments | `0x081788e0` | Calls the six-argument overload with movement type 1. |
| `EclRegisterMovement`, six arguments | `0x08178870` | Keeps existing dimensions and delegates to animation registration. |
| `EclRegisterAnimation` | `0x08178450` | Captures origin/destination and clock, uses minimum 1 ms and stores float velocity components. |
| `EclUpdateAllAnimations` | `0x08178a20` | Type 1 interpolates each axis, snaps at duration equality, then removes completed animation. |

Decompiler ROUND wording was checked against disassembly. At `0x08178da7` and
`0x08178dd8`, native multiplies the elapsed clock by a stored float rate. It
sets x87 control-word rounding bits to `0xc` before FISTP at `0x08178dba` and
`0x08178deb`, then adds the origin. This truncates signed displacement toward zero;
rounding the final coordinate would differ for negative fractional movement.

| Element | Initial rectangle x,y,w,h | Destination | Resource |
| --- | --- | --- | --- |
| `start_localhost` | 230,200,64,78 | unchanged | `start/localhost_linux.tif` |
| `start_key` | 330,220,32,32 | unchanged | `analyser/nonsecure.tif` |
| `start_keylink` | 287,235,42,4 | unchanged | horizontal connection |
| `start_target` | 690,320,100,100 | 490,320 | `start/publicaccessserver.tif` |
| `start_lock` | 650,340,32,32 | 450,340 | `analyser/secure.tif` |
| `start_locklink` | 682,355,31,4 | 482,355 | horizontal connection |

The three destination moves use 500 ms. Native server arrival requests
newmail.wav; audio remains M10. Native's following 800-ms timer enters dialling,
which remains M8a4. The current rule deliberately schedules neither operation.
Strict timer equality and actual-dispatch time remain the M8a2 contract.

## Source and standalone mapping

The [source record](../source-revisions/2026-11-03-loading-scene.json) compares
first-loading, button animation and rendering with the initial inventory at
source HEAD `46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e`, clean. Source code supplies
the macOS resource variant and horizontal covered-pixel adaptation. No ScummVM
graphics, global animation registry, dialler or audio implementation is imported.
The source notice remains in LoadingScene's implementation.

The same selected `org.hackerelite.base:onboarding.initial-loading` behavior owns
phase order, waits, geometry and movement in the retired Lua module.
No new string or persistent-state schema is introduced. Base `0.9.0`, scene
feature `initial-loading-scene-v1` and runtime v9 describe the added hosts. The
[pack guide](../CONTENT_PACKS.md#implemented-m8a3-loading-scene) specifies signatures,
ID/range/count limits, staging and custom replacement. Earlier v1-only custom
rules retain their caption/wait capability without scene hosts.

[LoadingScene](../../src/ui/loading_scene.h) owns candidate elements and movement,
with shared decoded images and a borrowed retained resource mount. Host calls
validate/decode before successful explicit nil return publishes any new controls.
Failed calls discard all staged commands, cancel accepted movement at the last
visible position and preserve common feedback/Return without default fallback.
The view owns SDL textures and retains their source images. Return is raised in
the shared control manager so custom art cannot cover its pointer route.

The four symbolic assets map to known resource paths, with no arbitrary filename
or script filesystem API. macOS resource sets select localhost_mac; Windows/Linux
sets select localhost_linux regardless of host OS. This does not claim macOS
executable parity. Images use existing 0.85 alpha preparation but opaque RGB draw,
clipped at natural size. Retail raster labels remain English asset bytes and are
not added to string tables. Custom image packaging remains future work.

Horizontal connection coverage follows the source adaptation: x+1 through
x+width-1 inclusive, at y and y+1, under the control clip. Adopted RGB is
77,128,255. The earlier source OpenGL comparison reported red 76; neither that
comparison nor this slice establishes native Linux runtime raster parity.
Vertical/diagonal link APIs are not added for this horizontal-only use case.

## Checks and remaining limits

The existing initial-loading contract now checks strict caption/local/server
timers, complete arrival geometry, signed fractional movement, middle/final
coordinates, late frames without phase skipping/backdating and wrapped clocks.
It exercises the app's actual controller, early Return, fresh login, queued Exit
termination and unchanged disposable profile bytes.

Custom cases check image clipping and opaque RGB, exact horizontal pixels and
viewport clipping, pointer defaults/passive links, overlapping-art Return,
missing scene feature, unknown/missing/corrupt assets, resource variant selection,
invalid IDs/ranges, duplicate commands,
element/command bounds and complete rollback. A later failing call preserves
accepted elements and stops their pending movement. Existing localized caption,
grapheme, provider failure and owner-cancellation checks remain in the driver.

Installed native checks and retail captures are recorded in
[historical slice log](../STATUS.md#historical-checks). Synthetic checks use original generated TIFFs;
retail resources and captures remain outside Git. No audible validation, native
runtime comparison, full onboarding, save compatibility or whole-language
localization is established. Other platform execution remains unverified.
