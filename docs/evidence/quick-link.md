# Quick-link connection

Dialling a saved link resets the planned route, retains the selected address through
keypad completion and resets the route again on completion. Map dialling instead uses
the live route.

## Evidence

Fresh read-only reads identify Uplink at /Users/alex/Uplink.gpr, exact program
/Linux/uplink.bin.x86, x86:LE:32:default/gcc, image base 0x08048000, 6,710 analyzed
functions and idle analysis. Program options and disk bytes identify SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d` at
/Users/alex/Downloads/gog_uplink_hacker_elite_2.0.0.4-extracted/data/noarch/game/uplink.bin.x86.
Reads use saved revision 1792877132011:770c9b27:3, unsaved false. Manager status,
instances and doctor were checked; doctor retains the basename/qualified-program
mismatch, while exact MCP metadata proves the open program. No native execution,
annotations or binary changes were made.

| Qualified Linux anchor | Address | Observed contract |
| --- | --- | --- |
| LinksScreenInterface::LinkClick | 0x080a1300 | Expanded-map mode 2 blocks the action. Resolve released row plus base offset; valid rows disconnect/reset, then dial the selected address at (100,100), mode 5. The remote page remains. |
| PhoneDialler::DialNumber | 0x0807d460 | Copy the entire number into owned memory before registering/creating the keypad. |
| LinksScreenInterface::AfterPhoneDialler | 0x080a1200 | Use the callback address: disconnect, reset, append that address, connect, then RunNewLocation. Intervening route edits cannot choose the destination. |
| Connection::Reset / AddVLocation | 0x08120a40 / 0x08120950 | Reset to the physical owner location; append only when absent. Localhost therefore remains a single hop. |
| App::RegisterPhoneDialler / Update | 0x0804cea0 / 0x0804dad0 | Replace the prior singleton; game update precedes dialler update; completion precedes unregister. |
| PhoneDialler::UpdateDisplay | 0x0807cc60 | Existing digit cadence/cues; mode 5 forwards the owned number to the Links callback. |
| Connection::Disconnect / Connect | 0x0811fff0 / 0x08120520 | Remote-host changes accompany native logging, trace/security/LAN and timestamp effects. Those world effects remain outside the supported standalone model. |

Standalone checks supported destinations before replacing a keypad or route.
Unsupported rows preserve the accepted connection presentation. Native assumes
a complete world and does not have that restricted destination set.

## Standalone mapping

Desktop rechecks the released row before preparing the quick dial. The
reset route, header, caption and keypad prepare together so an error leaves
the previous connection and controls intact. Native disconnects before
allocating the keypad.

The dialler retains the address separately from the editable route and
saved snapshot. Quick completion rebuilds the route from localhost and
the retained address. It then uses the same [admission and landing
transaction](desktop-connection.md#policy-and-publication) as the map.
Replacing a dial replaces its mode and pending address. Closing the
desktop retires the keypad. The pending address is never saved.

The [quick-link checks](../../tests/desktop_quick_link.py) cover row deletion,
paused dialling, live route edits, localhost, failed replacement and switching
between map and quick-link modes. The [Lua scenarios](../../tests/lua/scenarios/arrival.lua)
exercise the same replacement landing through both paths. These synthetic
checks cover the standalone transition and leave physical input and
post-publication GPU failures untested.
