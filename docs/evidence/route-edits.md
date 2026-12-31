# Expanded-map route edits and loading

Route edits cover disconnected locations, planned-route reset and saved-route
loading. Dialling, authenticated access and tracing have separate owners.

## Native contract

Fresh project/open-program/options/analysis reads on 2026-11-04 establish
`/Users/alex/Uplink.gpr`, `/Linux/uplink.bin.x86`, x86:LE:32:default/gcc,
base 0x08048000, SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Analysis is idle/analyzed with 6710 functions. Function reads report saved
revision 1792877132011:770c9b27:3 without unsaved changes. Manager status and
instances respond; doctor retains its basename/qualified-program mismatch.
Exact MCP project/program metadata establishes identity. No native execution
or Ghidra mutation was performed.

| Function | Address | Observed behavior |
| --- | --- | --- |
| WorldMapInterface::LocationClick | 0x08087060 | Connected routes receive disconnect-first text. Otherwise identify the clicked address, toggle it, then open/play sounds/addlink.wav. |
| Connection::AddOrRemoveVLocation | 0x08120a90 | Search from hop 1; delete/remove the matching single hop, otherwise call AddVLocation. Other hop order is retained. |
| Connection::AddVLocation / LocationIncluded | 0x08120950 / 0x0811fc90 | Membership searches all hops, including localhost. Append a copied address only when absent. |
| WorldMapInterface::LoadConnectionClick / LoadConnection | 0x08082490 / 0x08082390 | Connected routes receive disconnect-first text. Otherwise Reset, then append saved entries in order through AddVLocation. No success caption or sound call. |
| Connection::Reset | 0x08120a40 | Delete/empty the route, add the owner's gateway address and clear two additional native fields. Those fields are not represented by the supported standalone state. |
| WorldMapInterface::CancelClick | 0x08086be0 | Close if connected; also close when remote host and target are localhost. Reset only when disconnected. |
| Connection::GetTarget | 0x0811fac0 | Return the final route entry, or null for an empty list. |
| Person::IsConnected / Connection::Connected | 0x081639f0 / 0x0811ffa0 | Compare the owner's gateway and remote addresses. The existing standalone connected flag represents this supported distinction. |
| SgPlaySound | 0x08173680 | Cached sample, Mix_VolumeChunk 32 of 128, one channel request. Missing WAV returns without playback. |

The source toggles one hop from index 1, resets to localhost, restores saved
entries excluding localhost and refreshes temporary locations before addlink.
Existing session integrity requires unique, known addresses, so native duplicate
suppression on Load is equivalent for valid supported records. Invalid saved
routes reject rather than being repaired. Empty snapshots produce localhost.
Gateway Cancel keeps a planned multi-hop map open, then closes on a second Cancel
with only localhost. Source/standalone remote-host state is incomplete; native
remote-specific collapse and Reset's extra fields remain outside this contract.

## Selected policy and publication

The [expanded view](../content/runtime.md#expanded-map) chooses append or
remove from clicked-address membership and selects `addlink.wav` at 25% gain.
It loads a saved route silently, resets to localhost for an empty snapshot
and shows a rejection at 50 ms per grapheme for connected edits or loads.
[Save](route-snapshot.md) remains available while connected.

The [route planner](../content/runtime.md#expanded-map) computes the
proposal from the authorized command and its source route. `SessionRouteEdit`
rejects connected route changes and validates known, unique, localhost-first
routes with a 256-hop bound. It checks the
session revision, connection and both routes again at commit. The adapter
prepares candidate state, feedback, sound capacity and a copied layout first.
Controls that retain an address/ID keep their identity,
callbacks, pointer/hover and localhost target. Removed controls detach through a
reversible registration scope; new callbacks/text and all bounds prepare before
publication. Failure restores registrations and retains old route/layout/pixels.
An invalid command reports failure without retry or fallback.

ButtonManager::Replacement defaults to clearing interaction for mode switches.
Its new Retain option preserves pointer/tooltip and surviving control state while
clearing removed highlight/press targets. It does not transfer state by temporary
numeric IDs, which can now refer to another address.

ExpandedMap owns the standard 16-per-invocation/64-pending sound queue. Capacity
prepares before route/UI publication; commands publish afterward. Desktop drains
its navigation queue and the map queue, at most 128 commands together. Frontend
drains after each event/update and executes through the existing shared cache,
voice pool, gain and device owner. Owner cancellation/failure/retirement clears undrained map
cues; hidden owners cannot deliver them, and reopening clears stale requests.
Unavailable samples skip through existing once-per-key feedback after the route
has changed, matching mutation-before-audio. Invalid host resource/gain or queue
limits reject the whole invocation before mutation.

## Checks and limits

The [route-edit contract](../../tests/expanded_map.cpp) covers route order,
temporary controls, snapshot independence, hidden hops, connected rejection
and retained pointer and control identity. The [Desktop scenario](../../tests/lua/scenarios/expanded_map.lua)
checks default and replacement route order, saved snapshot independence,
sound commands, and rejection of invalid proposals. These synthetic checks do
not establish physical input, audible output or exact native rendering.
