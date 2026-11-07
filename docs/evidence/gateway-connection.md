# Gateway disconnect and movement

L1c7 retires the historical gateway provider API. [C++ gateway connection](cpp-gateway-connection.md)
records current ownership and checks; boot remains separately selected.

M8b7a makes Done prepare the selected disconnect/departure/arrival scene. Its
original terminal intent marked the then-pending dialler boundary.
[M8b7b](gateway-dialling.md) now extends that boundary through dialling and
acknowledgement, leaving checked completion pending. Neither slice writes completion
or starts a world session.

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
| `ScriptLibrary::Script35` | `0x08060610` | Existing server x<640 departs; x>640 replaces it with the arriving gateway; x=640 schedules nothing. After arrival, absent old server creates PhoneDialler at 400,170 for 127.0.0.1. This last operation is deferred. |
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
sound requests exist, but M10 owns their implementation and audible acceptance.
[Scene evidence](loading-scene.md) records the reused interpolation/pen/rendering.

## Source and standalone mapping

The [source record](../source-revisions/2026-11-03-gateway-connection.json) compares
consulted files with the immutable inventory and clean source HEAD
`46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e`. Source HEAD/status and all 149 captured
hashes remain unchanged. The source's departServer uses fixed link x=682. Standalone
uses the native current-lock formula for repeated departure, so that corner case
intentionally differs from the source implementation. No original file is edited.
Later source controller/session/autosave work, dialling, completion storage and
audio remain excluded.

[LoadingSequence](../../src/ui/loading_sequence.h), renamed from FirstLoading,
shares selected VM ownership, timer-before-movement order, caption reveal, Return,
errors and staged effects between explicit Initial and Gateway kinds. The two
behavior targets and host sets stay separate. LoadingScene adds cached images,
scoped bounds, removal and ordering. Removing/recreating an ID replaces its control;
reordering preserves accepted controls. The view draws the gateway behind the link.

`org.hackerelite.base:onboarding.gateway-connection` uses
`scripts/gateway_connection.lua`, exactly start/advance() -> nil and null persistent
state. Lua owns phase geometry, delays, position branches and terminal intent.
The one visible native caption is `org.hackerelite.base:gateway.connection.establishing`.
Failure/pending messages are authored and kept in both English and the authored
LTR pseudo-locale. [Pack provenance](../../packs/org.hackerelite.base/provenance/gateway-connection.json)
and the [public API](../CONTENT_PACKS.md#implemented-m8b7a-gateway-connection-movement)
record text ownership and bounded operations. Custom providers use the same selected
activation path and may suppress the scene without resources. No default fallback.

Frontend constructs the selected model, validates requested text/images and uploads
cached textures before releasing explanation. Default startup caches the future
gateway, so its absence leaves Done and the checkpoint intact. Close the error and
retry Done after restoring resources. Return prepares fresh login before releasing
connection owners. Provider failure discards pending scene/caption/delay/request
changes, stops accepted movement and leaves controls and Return usable.

Base 0.17.0/runtime v17 version the added hosts. Lua 5.5.1/numeric patches, API 1
and dependency/toolchain pins are unchanged. HEONBD01's schema stays fixed; v16
identity receives no automatic conversion or playable restoration. The selected
checkpoint is not rewritten and no `.tmp` completion companion is created here.

## Verification boundary

`gateway-connection-contract` checks default geometry, blank entry, strict timer
and movement equality, midpoint/final positions, caption completion, rollover,
late dispatch, repeated departure's dynamic offset, exact-640 stop, link layering
and one terminal intent. It retains future art after deleting the loose source.
Custom checks cover French text, frozen source/VM locals, suppression, scene order,
remove/recreate identity, rollback, cancellation, wrong types/results, module-only
host calls, undeclared features, unknown roles/fields/controls and bounded work.
Frontend checks cover missing future art, Done retry, unchanged checkpoint bytes,
explicit pending dialling, Return and unrelated opaque profile preservation.

Initial-loading contracts exercise the shared refactor. Explanation and neighboring
onboarding/profile checks exercise ownership and destination integration. M8b7a
retail checks captured disconnect, departure, arrival and pending dialling using
both Linux DEFCON and macOS original-map resources; M8b7b extends that route.
They use disposable profiles and installed ICU/base from a different working directory.
These are resource and standalone-rendering checks on the host, not native executable
or cross-platform parity. PROGRESS records executed commands/results separately
from configured CI. M8b7b supplies dialling/acknowledgement. Checked completion,
session/startup, audio and whole-language support remain pending.
