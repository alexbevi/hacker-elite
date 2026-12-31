# Live map connection and public-server pages

Map dialling completes against the live route. A [saved-link dial](quick-link.md)
retains the selected address. Both use the same admission and landing checks.

## Native identity and source

Fresh read-only Ghidra reads identify Uplink, /Users/alex/Uplink.gpr, exact program
/Linux/uplink.bin.x86, x86:LE:32:default/gcc, base 0x08048000, 6,710 analyzed
functions and idle analysis. Imported options and disk bytes identify SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d` at
/Users/alex/Downloads/gog_uplink_hacker_elite_2.0.0.4-extracted/data/noarch/game/uplink.bin.x86.
Reads use saved revision 1792877132011:770c9b27:3, unsaved false. Manager status,
instances and doctor were checked. Doctor retains the known basename/qualified
program mismatch; exact MCP metadata identifies the open program. No native
execution, annotations or binary changes were made.

| Qualified Linux anchor | Address | Recovered contract |
| --- | --- | --- |
| WorldMapInterface::ConnectClick | 0x08086ed0 | Disconnected expanded map collapses silently and dials the route target at (100,100), mode 3. |
| WorldMapInterface::AfterPhoneDialler | 0x08086e80 | Ignore the callback number, call Connection::Connect on the live route and RunNewLocation. |
| Connection::Connect / Connected | 0x08120520 / 0x0811ffa0 | Assign remote host from GetTarget. Connected compares physical and remote addresses. Native also updates timestamp, logs, trace/security/LAN and plot state, outside the supported model. |
| RemoteInterface::RunNewLocation / Create / RunScreen | 0x080aed20 / 0x080aea40 / 0x080ae120 | Retire the old page, reset remote metadata, create page 0 and collapse expanded mode on remote changes. Availability/private-computer restrictions are not represented. |
| WorldGenerator::GenerateUplinkPublicAccessServer | 0x08161640 | Fixed 234.773.0.666 address, About page 0 -> Menu 1 -> Membership 2. Other registration/security pages are outside this gameplay slice. |
| MessageScreenInterface::Create / ReturnKeyPressed | 0x080a5400 / 0x080a5890 | About geometry and 2000-ms reveal; immediate acknowledgement to declared next page. |
| MenuScreenInterface::Create | 0x080a4830 | Two accessible rows, 500/1000-ms movement and shared icon/text actions. |
| DialogScreenInterface::ReturnKeyPressed | 0x080985d0 | Call the configured Membership Continue widget's MouseUp. |
| PhoneDialler::DialNumber / UpdateSpecial / UpdateDisplay | 0x0807d460 / 0x0807cfa0 / 0x0807cc60 | Zero time boundary, >109-ms cadence, skipped bytes, one digit per update and continuation before removal. |
| App::Update / Game::IsRunning | 0x0804dad0 / 0x0805a590 | Game update precedes the gameplay dialler; positive speed gates it. |
| idle / EclUpdateAllAnimations | 0x08050d10 / 0x08178a20 | UI animations run before App::Update, independently of simulation pause. |

The earlier [dialler](desktop-dialler.md) and public-server
[About](public-server-about.md), [Menu](public-server-menu.md) and
[Membership](public-server-membership.md) records retain their geometry/numeric
contracts. Source buttons.update runs before Desktop.update; source Desktop gates
Return behind pause. The standalone therefore continues public reveal/movement on
UI time while pausing dial progression and Return; mouse actions remain available.

## Policy and publication

For both map and saved-link requests, the [dial request policy](../content/runtime.md#desktop-dialler)
chooses whether to dial or issue a notice. [Desktop](../../src/app/desktop.cpp)
checks destination availability before replacing the keypad. A successful map dial
collapses the expanded map silently, retaining the old remote page and
planned and saved routes. The keypad advances only at positive speed.
Completion checks registration ownership and resolves the current route
again. A reset therefore returns to gateway Links. An unsupported last hop
keeps the remote page, route and map mode and reports the unavailable site.

The session prepares [admission](../content/authentication.md#connection-admission).
Rejection prepares the gateway failure notice. On success the
[game entry](../content/runtime.md#game-entry) selects a compatible landing.
The default public server starts at About, matching native page zero.
Selecting another permitted page is a standalone extension. A failed provider
or control replacement leaves the old page in place and retires the completed
keypad. Desktop publishes the prepared connection, HUD location, map caption
and page only after preparation succeeds.

[About](public-server-about.md), the [menu](public-server-menu.md),
[Membership](public-server-membership.md) and [registration](registration.md)
share pack forms with onboarding. Embedded pages borrow Desktop controls and
dialogs, omit the onboarding exit and leave the HUD intact. Retiring
a page removes its own controls, including offscreen rows. Unrelated
dialogs survive. Desktop loads menu art on first use. If a destination fails
to load after connection, the previous page can retry without redialling.
The dial failure policy above applies to connection transitions.

The dialler and its pending target are transient. Landing selection adds no
save fields and performs no immediate write.

## Checks and limits

The [map tests](../../tests/desktop_connection.cpp) cover route edits,
pause, cues, redial, HUD publication and teardown. The
[arrival scenarios](../../tests/lua/scenarios/arrival.lua) exercise replacement
menus, rejection, an incompatible landing, lost dialler ownership, control
conflicts and failed glyph preparation. [Public forms](../../tests/lua/scenarios/public_server.lua)
cover acknowledgement, movement, navigation and reload.

The real Frontend test observes an authored digit WAV through SDL dummy postmix,
with native quarter sample gain and saved effects master gain. Failed logoff retains
its pending keypad; successful retry retires it. This proves local delivery through
the shared consumer. Synthetic runs do not establish physical listening,
native execution, pixel parity or recovery from allocation or GPU failure
after publication.
