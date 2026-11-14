# Desktop disconnection and acknowledgement

M11b3a consumes a connected map's Disconnect request, resets the supported live
route and presents the gateway notice. Acknowledgement returns to Links. Normal
connection/dialling and native world side effects remain subsequent slices.

## Native identity and source

Fresh read-only Ghidra reads identify project Uplink, /Users/alex/Uplink.gpr,
exact program /Linux/uplink.bin.x86, x86:LE:32:default/gcc, base 0x08048000,
6,710 analyzed functions and idle analysis. Imported options and the disk input
identify SHA-256 `ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
The input is /Users/alex/Downloads/gog_uplink_hacker_elite_2.0.0.4-extracted/data/noarch/game/uplink.bin.x86.
Reads use saved revision 1792877132011:770c9b27:3, unsaved false. Manager status,
instances and doctor were checked. Doctor retains the known basename/qualified
program mismatch; exact MCP metadata identifies the open program. No native
execution, annotations or binary changes were made.

The read-only source remains clean at 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e.
[Six source hashes](../source-revisions/2026-11-04-desktop-disconnect.json) identify
Desktop, world_map and gateway reference bytes without replacing the initial
inventory. Desktop matches the previously adopted desktop revision; map/gateway
match the initial inventory. Existing notices remain. Transactional preparation,
selected host bindings and synthetic tests are authored here.

| Qualified Linux anchor | Address | Recovered contract |
| --- | --- | --- |
| WorldMapInterface::ConnectClick | 0x08086ed0 | Connected branch remembers mode, disconnects/resets, runs new location then page 1, and restores large mode when needed. No extra disconnect cue. |
| Connection::Disconnect | 0x0811fff0 | Assign the owner's gateway as remote host and clear connection fields; also perform native log/security/trace/account work outside the supported model. |
| Connection::Reset | 0x08120a40 | Empty the route, add the owner's gateway, clear two additional native fields. |
| RemoteInterface::RunNewLocation | 0x080aed20 | Remove prior remote page, reset guest/security/page metadata and create page 0. |
| RemoteInterface::RunScreen | 0x080ae120 | Replace the remote page and collapse an expanded map. |
| WorldGenerator::GenerateLocalMachine | 0x081557a0 | Gateway page 1 has blank headings, Connection terminated by Gateway, next page 0. Page 2's remote-host termination is distinct. |
| DisconnectedScreenInterface::Create | 0x08098e60 | Headings at (80,60,350,25)/(80,80,350,20), body (50,120,400,30), explicit 2000-ms reveal, OK (270,380,100,20), Click to close this screen tooltip. |
| DisconnectedScreenInterface::ReturnKeyPressed / Click | 0x08099370 / 0x080993e0 | Acknowledge through the declared next page when it is not -1. |

Source Desktop::disconnect retains savedRoute, remembers expanded mode and
refreshes HUD location after changing remote state. It directly creates the notice
rather than transient page-0 controls. Source Desktop::handleEvent gates Return
behind the HUD pause check; mouse controls remain active. Source GetKeyCharacter
maps Return and keypad Enter regardless of modifiers. The standalone preserves
that supported ordering. The existing float-rate caption mechanism reveals whole
graphemes and continues on real UI time while simulation is paused.

## Policy, text and publication

The selected org.hackerelite.base:desktop.navigation provider declares
`desktop-disconnect-v1`, which requires desktop-navigation-v1. The default handles
map/disconnect with host.disconnect and owns the notice IDs, 2000-ms duration and
subsequent gateway/continue -> Links choice. Catalogs own the new body/tooltip;
existing blank and OK IDs are reused. The same host permits explicit custom
navigation replacements, their text and duration. A provider may suppress or
redirect a request. There is no C++ default rule or fallback after provider failure.

The host accepts five qualified string IDs and a duration in 1..2^31-1 ms. It is
available only inside a live connected navigation request, not startup. It stages
one effect. C++ validates a disconnected candidate with localhost-only route,
prepares immediate HUD location without advancing its clock/policy, validates full
notice layout/drawing, and prepares the caption. A successful typed nil return
precedes destination-control registration and, when expanded, selected map
presentation/layout preparation against the candidate. The old remote and map
registrations detach through the reversible ButtonManager transaction. Colliding
foreign controls reject before mutation. Any failure in this preparation restores
old registrations, route, remote page, map mode and header; navigation cancels once
with existing action-failed feedback. Wrong returns, a second effect, invalid host
arguments, catalog/layout errors and script/budget failures never publish.

After preparation, location/route/connected state and prepared controls publish.
The snapshot, agent, generation/revision, date, speed, session RNG and profile files
do not change. Compact status and expanded status/undrained cues clear. Expanded
mode, camera/phase and selected map VM survive the notice, with localhost geometry
refreshed against the retained viewport. This retained owner is the existing
standalone adaptation; native recreates large-map controls. Acknowledgement uses
normal remote navigation, collapsing large mode silently before Links. Return is
ignored while paused; OK remains usable. Old reveal state retires with the notice.
There is no immediate persistence or new session/provider-state field.

No extra disconnect sound is issued; ordinary shared press feedback still applies.
Navigation play_sound remains limited to a staged map-mode effect, so it cannot
be combined with disconnect. A later reveal/layout error cancels navigation and
the reveal once; it does not undo an already accepted disconnection. Allocation
failure is not fault-injected.

Base 0.40.0 and runtime org.hackerelite.lua-5.5.1.v40 record the added surface.
API 1, Lua/numeric patches, dependencies and save wire versions stay fixed.
Prior gameplay identities reject read-only; translation-only edits stay compatible.

## Checks and remaining boundaries

The separate desktop-disconnect-contract reuses the map-handoff executable and
authored resources. It checks compact/expanded disconnection, paused and early
acknowledgement, native geometry/IDs, retained viewport/control identity, immediate
header, English/pseudo-locale drawing, reveal timing and untouched session/files.
Custom suppression, redirect, Unicode notice and all preparation/error boundaries
are separate from default behavior. Failed acknowledgement retains the accepted
notice/expanded map and freezes reveal without fallback. Installed checks use
installed ICU/base separately from the installed application's asset-free smoke.
Exact commands/results are in [historical slice log](../STATUS.md#historical-checks).

Tests start from a valid authored connected SessionState; ordinary gameplay cannot
yet establish that state through Connect. Native access logs, trace/security/LAN
monitor teardown, account revocations and their optional login-lost list, guest/
security/availability/private-computer metadata and extra Reset fields have no
standalone world model. They are explicitly unsupported, not assumed empty or
successful. Destination selection and pending dialling follow next. Synthetic
checks do not prove native runtime/visual parity, physical input/audio, original
save compatibility or other-platform acceptance.
