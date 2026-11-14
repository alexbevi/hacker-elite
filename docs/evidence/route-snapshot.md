# Expanded-map route snapshot

Historical API. [L1d5](cpp-expanded-map.md) records current C++ ownership,
retirement and checks.

M11b2a implements Save independently of route editing/loading. The acceptance
condition is a copied, ordered route and selected feedback, with no partial
mutation after a rejected provider call. Connect/disconnect and dialling remain
outside this slice.

## Native evidence

Read-only Ghidra checks on 2026-11-04 establish project `/Users/alex/Uplink.gpr`,
program `/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, image base 0x08048000 and
SHA-256 `ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Analysis is idle/analyzed with 6710 functions. Reads report saved revision
1792877132011:770c9b27:3 without unsaved changes. Manager status/instances respond;
doctor still reports its known basename/qualified-program mismatch. Exact MCP
project, open-program and Program Information responses establish the identity.
No binary execution, symbol mutation or annotation was performed.

| Function | Address | Observed contract |
| --- | --- | --- |
| WorldMapInterface::SaveConnectionClick | 0x08082630 | Resolve the map owner, call SaveCurrentConnection, then register the caption "Connection saved". There is no connected-state guard, resource read or sound call. |
| WorldMapInterface::SaveCurrentConnection | 0x08082500 | Delete the previous saved-list data, empty it, then copy every connection hop in order into separately allocated 24-byte address buffers. Localhost is included. No filesystem/save call occurs. |
| EclRegisterCaptionChange | 0x08178780 | Call the timed overload with strlen(text) * 50 ms and the supplied callback. |

The source saveClick copies SessionState::route into savedRoute and animates the
same caption. Its session field is already serialized by the standalone format.
Native stores this list in the map owner, whereas the adopted source stores it
in session state; this slice preserves the source's persisted snapshot boundary.
It does not claim exact native save-file compatibility. The
[source record](../source-revisions/2026-11-04-route-snapshot.json) identifies the
unchanged world_map inputs against the initial inventory.

## Pack and host mapping

The existing selected `org.hackerelite.base:desktop.expanded-map` provider keeps
its three transient exports. New opt-in feature desktop-route-snapshot-v1 requires
desktop-expanded-map-v1 and adds save_route() -> nil during live activate only.
The host captures the complete current route; it accepts no caller-supplied hops.
A provider may append one existing status(id, ms_per_grapheme) call after it.
This is one compound snapshot effect, not two independently published effects.
A second snapshot/status, another effect, status-before-snapshot, script/type/
budget failure or invalid caption discards the entire invocation.

Default Lua handles Save through save_route followed by
org.hackerelite.base:map.expanded.connection-saved at 50 ms/grapheme. English text
is native; en-xa is authored. Qualified IDs and lookup grants allow a custom
provider to use its own text, omit feedback, suppress or redirect the action.
Older request("save", "") remains a checked intent with an unavailable Desktop
consumer; it is not a second active default rule.

C++ rechecks session publication, route and connected state after the typed nil
return. It validates a candidate SessionState with the copied savedRoute and
prepares any caption before publishing. Vector swap and statically checked
nonthrowing moves publish the snapshot and reveal together. The live route,
connection, clock, speed, RNG and storage are unchanged by this operation.
There is no sound command and no implicit profile write. Existing autosave,
logoff and shutdown consumers may later persist this already-supported field.
Snapshot data is independent of later route edits; replacing it does not require
disconnection. A localhost-only route is valid.

Base 0.38.0/runtime org.hackerelite.lua-5.5.1.v38 record the added host operations.
API 1, Lua 5.5.1/numeric patches, session/checkpoint wire versions and persisted
provider schemas stay fixed. Gameplay identity changes; prior identities reject
read-only. Catalog-only changes remain outside gameplay identity.

## Verification boundary

The expanded-map contract uses authored resources and checks disconnected,
connected and localhost-only copies, order/replacement/independence, exact English
caption timing while paused, custom Unicode/silent feedback, feature/scope grants,
and rollback after candidate-integrity/script/type/budget/duplicate/layout/timing
errors. The Desktop
handoff contract checks the actual Save callback, selected caption, no new cue and
unchanged files/RNG through the composed owner. Existing persistence checks cover
the savedRoute field; this slice changes neither its wire representation nor its
storage trigger. Exact commands and results are recorded in [historical slice log](../STATUS.md#historical-checks).

These tests are separate from native execution, physical mouse/listening checks,
full GL/font/random parity and other-platform acceptance. Allocation failure is
not fault-injected. Route edit/reset/load consumers and addlink feedback remain
M11b2b; connection and dialling remain M11b3.
