# Expanded-map route edits and loading

Historical API. [L1d5](cpp-expanded-map.md) records current C++ ownership,
retirement and checks.

M11b2b consumes disconnected location edits, planned-route reset and saved-route
loading. Native connection/dialling, cached access and tracing remain separate.
The source remains read-only at 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e; the
[two-path record](../source-revisions/2026-11-04-route-edits.json) identifies the
unchanged world_map inputs.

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

Existing desktop.expanded-map exports remain unchanged. Opt-in
`desktop-route-edit-v1` adds route_contains(address),
change_route(operation,address) and play_sound(resource,gain). Default Lua chooses
remove versus append from the captured clicked-address membership, requests
quarter-gain addlink after either edit, loads silently and resets planned routes.
Connected edit/load uses the existing catalog-owned rejection at 50 ms/grapheme.
No new display string is needed. Save retains M11b2a's separate host and caption.

C++ grants append/remove only for the clicked non-localhost address, rejects
connected mutation and validates known/unique/local-first routes with the existing
256-hop bound. Reset/Load require an empty address. Load rechecks savedRoute as
well as the route/connection, session revision and clicked input. Providers may
redirect or suppress policy through the same hosts; no C++ default rule is active.

A successful typed nil return stages one route change, optional selected status
and bounded cues. Candidate state, text and sound capacity prepare first. Marker/
label inputs and a copied layout prepare through the selected present export with
activate hosts disabled. Controls that retain an address/ID keep their identity,
callbacks, pointer/hover and localhost target. Removed controls detach through a
reversible registration scope; new callbacks/text and all bounds prepare before
publication. Failure restores registrations and retains old route/layout/pixels.
A failed provider cancels once with existing action-failed feedback and no retry
or fallback. Tests sample preserved pixels and check control identity; allocation
failure is not fault-injected.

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

Base 0.39.0/runtime org.hackerelite.lua-5.5.1.v39 record these host operations.
API 1, Lua/numeric patches and save wire versions remain fixed. Live agent,
publication revision, generation, clock/RNG, saved snapshot and files remain
unchanged by route editing. Older gameplay identities reject read-only; catalog
changes remain outside gameplay identity. No new session field/schema is added.

## Checks and limits

The separate route-edit-contract reuses expanded-map fixtures/executable. Authored
checks cover default ordering, temporary removal/reindex, snapshot independence,
empty and hidden-hop Load, connected rejection, retained pointer/control identity,
custom reset/load/Unicode/cues, feature/scope errors, queue limits, provider errors
and preparation failure. Existing expanded-map checks retain snapshot/zoom/reveal
coverage. Desktop checks exercise route/reset/load and forward addlink to the real
Frontend audio consumer with authored WAVs. Installed checks distinguish the app
from built test executables using installed content. Exact commands/results are
in [historical slice log](../STATUS.md#historical-checks). These checks do not establish native execution, physical input/
listening, full font/GL/random parity or other-platform acceptance.
