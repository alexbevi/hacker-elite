# Quick-link connection

M11b3c consumes the released saved-link row through selected desktop.navigation.
A quick dial resets the route before showing the keypad, retains its original
address and resets again at completion. Map completion still uses the live route.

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

[Source hashes](../source-revisions/2026-11-05-quick-link.json) cover Desktop,
LinksInterface and PhoneDialler at clean source HEAD
46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. Source Desktop checks supported destinations
before resetting state; this authored boundary preserves the old keypad/route for
unsupported rows. The native code assumes world destinations, not that restriction.
The original source inventory and checkout remain unchanged.

## Standalone mapping

The existing Links rule still captures release-time index/address and validates it
when consuming the intent. Desktop retains that request for one selected navigation
invocation. desktop-quick-link-v1 adds scoped link_address, link_destination,
dial_link and connect_link hosts without changing start/request export shapes.
Default Lua queries capability, chooses dial/root page and uses the existing
localized destination-unavailable IDs. Default and custom providers share lookup.
See the [pack API](../CONTENT_PACKS.md#implemented-m11b3c-quick-link-connection).

C++ rechecks row identity before preparing a quick dial. It prepares the reset
candidate, header/caption and selected keypad before publishing any state. This
preserves the previous model/page on preparation errors, an intentional failure
handling improvement over native disconnect-before-allocation. The old keypad can
remain alive through reversible registration preparation, then retires before the
new owner publishes. Navigation failures cancel pending work without fallback.

The pending target is engine-owned transient widget identity, separate from the
editable route and saved snapshot. Quick completion prepares a fresh route from
localhost plus that target, validates the destination and uses the existing remote
publication transaction. Map and quick completion hosts reject the other mode.
Replacements set their own mode/target, including a custom completion redial;
ordinary page changes retain pending work. Pause, dialogs, logoff, teardown and
frontend sound delivery reuse the preceding [map connection](desktop-connection.md).
No new persistent field/schema, wire version, immediate save or catalog key is added.
Base 0.43.0/runtime org.hackerelite.lua-5.5.1.v43 record the new binding contract.

Authored checks cover release-position routing, connected/disconnected starts,
paused dialing, row deletion, live route edits, localhost, supported/unsupported
replacement and map/quick mode replacement. Separate custom cases cover suppression,
results/budgets/scope/features, constructor/control conflict, completion failure and
redial. Frontend integration consumes the same intents and command queues.
[historical slice log](../STATUS.md#historical-checks) records actual build/test/install results and platforms.

Account/bank routing, native world effects and remote metadata/restrictions remain
unsupported. These checks do not establish native execution, physical input/listening,
exact font/GL/fractional-clock/RNG/save parity or other-platform acceptance. Allocation/
GPU failure after publication is not fault-injected or a rollback guarantee.
