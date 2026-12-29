# Desktop disconnection and acknowledgement

The M11b3a Disconnect path clears the route and presents the gateway notice.
Acknowledgement returns to Links. See [Desktop connection](desktop-connection.md)
for dialling and connection publication.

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

The [Lua notice](../content/security.md#disconnection-notice) uses the
shared form, catalog and caption operations. The session prepares the route
reset and any [lost logins](connection-tracing.md#disconnected-lost-login-list).
Desktop stages the location, notice and map controls before committing the
session. Failed preparation restores the old controls and world. Failure to
open Links after a successful disconnect keeps the accepted notice and
freezes its reveals.

The default [Lua map policy](../content/security.md#disconnection-notice)
matches the native handoff. The standalone retains the expanded map's camera
and controls on manual disconnection, refreshes the localhost geometry and
clears its status. Native recreates the large map. The default Lua
acknowledgement policy collapses it silently when opening Links. The notice
adds no saved state or disconnect sound.

## Checks and remaining boundaries

[Manual disconnect](../../tests/desktop_disconnect.py) checks compact and
expanded maps, paused input, native geometry, glyphs, timing, translated
captions and rollback. The [Lua journey](../../tests/lua/scenarios/disconnected.lua)
runs after manual and [remote](../../tests/desktop_world.cpp) teardown. It
checks replacement, rejected F5, retained names, retired controls and the
serialized session through dismissal. These authored fixtures leave native
pixel parity, physical input and audio unverified.
