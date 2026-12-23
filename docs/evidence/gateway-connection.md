# Gateway disconnect and movement

Done opens the [gateway sequence](../../packs/hacker-elite/src/ui/screens/gateway_connection.lua).
After arrival the [dialler](gateway-dialling.md) runs through acknowledgement
before [checked completion](gateway-completion.md).

## Native evidence

Read-only manager status/instances/doctor, exact-path metadata/options and
function/decompilation/disassembly queries identify `/Users/alex/Uplink.gpr`,
program `/Linux/uplink.bin.x86`, x86:LE:32:default, gcc, base `0x08048000`, analyzed
state and 6710 functions. The imported SHA-256 matches the physical executable:
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Saved revision `1792877132011:770c9b27:3` has no unsaved changes. PID 9614 holds the
Uplink.rep files. Doctor's known basename/exact-path mismatch remains; exact-path
queries succeed. No Ghidra mutation or native executable run was performed.

| Anchor | Address | Contract |
| --- | --- | --- |
| `DialogScreenInterface::ScriptButtonClick` | `0x08098820` | Done calls Script34 before page 6 creates the status control. |
| `ScriptLibrary::Script34` | `0x0805f940` | Add local/key/lock/link scene if localhost is absent, request an ineffective disconnect caption, then schedule 800 ms. A later call removes the diagonal and schedules Script35 after 600 ms. |
| `EclRegisterCaptionChange` | `0x08178710` | Missing control returns -1; it queues no animation. The initial gateway status is blank. |
| `ScriptLibrary::Script35` | `0x08060610` | Existing server x<640 departs; x>640 replaces it with the arriving gateway; x=640 schedules nothing. After arrival, absent old server creates PhoneDialler at 400,170 for 127.0.0.1. |
| `GciMainLoop` / `GciTimerFunc` | `0x08176200` / `0x08176570` | Strict timer expiry dispatches before movement idle work; a new deadline begins at current dispatch time. |
| `EclRegisterMovement` | `0x081788e0` / `0x08178870` | Existing shared movement contract uses stored float rates, signed truncation and final snap at duration equality. |

Script34's initial geometry is local 230,200,64x78; key 330,220,32x32;
key link 287,235,42x4; lock 450,340,32x32; lock link 482,355,31x4;
diagonal 354,244,size104. The retained public server is 490,320,100x100.
The ignored disconnect wording is documented here but is not added as an unused
catalog entry. It never becomes visible on this route.

Departure moves server to 690,320 and lock to 650,340 over 500 ms. Before registering
movement, Script35 reads the lock's current x/y/width/height. The lock link target is
x+200+width, y-1+height/2. The establishing caption reveals over 600 ms; the next
Script35 timer is 1000 ms. A delayed dispatch observes the previous sample and can
repeat departure. At `0x08060635` CMP/JLE compares against 639; at `0x0806065a`
CMP/JG compares against 640. LEA at `0x0806072c` adds the current lock x, width and
200. These instructions establish the strict branches and dynamic repeat offset.

Arrival removes start_target, adds start_target2 at 706,320,64x80 and sends it to
the back. It moves to 506,320, with lock 450,340 and lock link 450+width,
339+height/2, over 500 ms. The next timer is 1000 ms. Native departure/arrival
sound requests are documented in [gateway sounds](gateway-sounds.md).
[Scene evidence](loading-scene.md) records the reused interpolation/pen/rendering.

## Source and standalone mapping

Standalone departure uses the native current-lock formula for repeated
gateway movement. This deliberately corrects an earlier fixed x=682 adaptation.

The [connection view](../content/runtime.md#connection-sequences) chooses
geometry, artwork, caption IDs, timing, position branches and completion.
[LoadingSequence](../../src/ui/loading_sequence.cpp) dispatches timers before
updating movement. [LoadingScene](../../src/ui/loading_scene.cpp) retains the
decoded images and orders the gateway behind the link. Reordering preserves
control identity. Removing and recreating an ID replaces its control.

Frontend constructs the selected model, validates requested text/images and uploads
cached textures before releasing explanation. Default startup caches the future
gateway, so its absence leaves Done and the checkpoint intact. Close the error and
retry Done after restoring resources. Return prepares fresh login before releasing
connection owners. Provider failure discards pending scene/caption/delay/request
changes, stops accepted movement and leaves controls and Return usable.

The sequence has no saved state. Returning during dialling preserves the
selected checkpoint and creates no completion companion.

## Verification boundary

`gateway-connection-contract` checks default geometry, blank entry, strict timer
and movement equality, midpoint/final positions, caption completion, rollover,
late dispatch, repeated departure's dynamic offset, exact-640 stop, link layering
and one terminal intent. It retains future art after deleting the loose source.
The [replacement fixture](../../tests/fixtures/view-packs/relay/manifest.json)
checks an independent schedule without artwork, two live owners, an unreachable
deadline and rollback of contradictory effects. Frontend checks cover failed
preparation, retry, Return and preservation of unrelated profile bytes.
Synthetic rendering does not establish native raster or physical audio parity.
