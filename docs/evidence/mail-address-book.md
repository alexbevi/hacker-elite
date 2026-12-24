# Composer address picker

The [composer](../content/runtime.md#mail-composer) opens a transient
address list from accepted mission contacts.

## Native reference

Read-only recovery on 2026-11-06 verified `/Users/alex/Uplink.gpr` through manager
status/instances, PID 9614's Uplink.rep files and MCP project information. Exact
program `/Linux/uplink.bin.x86` is x86:LE:32:default/gcc at 0x08048000, with 6710
functions and 33 memory blocks. Imported metadata and disk SHA-256 agree on
ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
Program Information reports analyzed=true. Reads retain revision
1792877132011:770c9b27:3, unsaved false. Doctor retains the known basename/path
mismatch; exact-path MCP reads succeed. No annotations or native execution were
performed.

| Native anchor | Observed contract |
| --- | --- |
| SendMailInterface::ToClick 0x0807e3b0 | Toggle at the To label's x-150,y. |
| IsVisibleAddressBook 0x0807d840 | Presence of sendmail_addressbook 0 indicates an open picker. |
| ToggleAddressBook 0x0807e090 | Enumerate the player's mission list in order, preserving duplicate contact strings. Register 140x15 rows at one anchor. Move row i to y+20*i over i*floor(500/count) ms. With no missions, register one No contacts row without AddressClick. Toggling an open list removes its contiguous row registrations. |
| AddressClick 0x0807e370 | Schedule To from the selected row caption with default duration, then close the list. Other draft fields/attachment are untouched. |
| EclRegisterMovement 0x081788e0/0x08178870 | Default to linear movement and delegate to EclRegisterAnimation with no caption target. |
| EclRegisterButton 0x081797e0/0x08179710 | Tooltip overload delegates to normal registration, which installs default callbacks. Contact rows explicitly replace those callbacks with AddressClick; the empty row does not. |
| SendMailInterface::Remove 0x0807e7d0 | Capture visible draft fields, remove composer controls, then close an open address/file list. |

[Caption evidence](field-captions.md) establishes default duration of target byte
count times 50 ms and native prefix overwrite/completion behavior.
[Launcher evidence](software-launcher.md) records the shared linear movement
arithmetic: store float velocity, truncate each displacement before adding origin,
and publish the exact destination at completion. Native zero intervals become
1 ms. The address list adds no new clock, RNG or sound policy.

## Source comparison and standalone mapping

The address picker uses saved SessionMission.contact values in order and
preserves duplicates. Closing removes only its scoped controls.

The [Lua picker](../../packs/hacker-elite/src/ui/panes/mail_pickers.lua)
chooses the toggle action, row order, labels, motion and reveal durations.
The adapter captures the raw contact for each row at opening. Mission
changes cannot redirect a click. Reopening refreshes the snapshot.

[MailPicker](../../src/ui/mail_picker.cpp) owns prepared row text,
controls and linear movement. At 1024x768 the anchor is 578,210; row width/height
are 140/15 and spacing is 20. New rows and their first draw prepare before old
rows retire. Cancellation/destruction removes only owned identities, preserving
foreign controls that reuse a name. The owner thread's renderer/fonts/theme and
control manager outlive the view. The view holds no session or script authority.

Display labels are provider-authorized MessageFormat values, separate from raw
recipient strings. Translating or prefixing a label cannot change the selected
recipient. Contact values remain protocol/user text; they are not translated
catalog IDs. The default empty label has no tooltip or selection callback,
following native registration rather than the source's generic row tooltip.
The shared button renderer follows the existing source adapter; native raster
parity is not claimed.

On selection the default view requests a To reveal of 50 ms per contact
byte and closes the list. Subject and Body keep their deadlines. Empty
targets preserve edits. Clear stops pending text work and leaves the list
open. Failure keeps accepted fields and rows, stops input and motion and
reports an error without fallback. Contacts are limited to 127 bytes.
Up to 256 unclamped rows can extend outside the viewport.

## Verification boundary

[Picker scenarios](../../tests/lua/scenarios/mail_pickers.lua) cover duplicate
contacts, snapshot order, movement deadlines, empty rows, sibling reveals,
translation, registration loss and failed publication. [Teardown checks](../../tests/mail_address_book.cpp)
verify that reused control names survive cancellation.
Fixtures use no retail assets. Native visual/audio parity, OS-level IME usability,
retail playthrough and other-platform execution remain separate acceptance work.
