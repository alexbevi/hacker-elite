# Composer address picker

Historical composer provider contract. [L1d13](cpp-mail-composer.md) moves its
fixed actions, prefill and picker policy into C++; catalogs remain translatable.
Desktop navigation is still pending retirement.

M13c1 opens a transient address list from mission contacts and selects a recipient
through the selected desktop.compose provider. File selection and sending remain
separate work.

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

[Ten reference paths](../source-revisions/2026-11-06-mail-address-book.json) record
composer, Desktop, control/animation, model and focused tests at clean source
revision 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. The source adapter uses the
saved SessionMission.contact list, preserves order/duplicates and removes only
its scoped picker controls. Files pending in the initial inventory are included.
The original source remains unchanged; file picking and mission execution are
excluded.

Selected desktop.compose Lua owns To toggle, row order, empty presentation,
movement durations and selection intent. MailComposer captures current raw
contacts for each activate call and retains the opening snapshot when rows
publish. A selected row keeps its captured value if missions later reorder/change;
reopening refreshes the snapshot. No live mission pointer is retained. Indices
are transient snapshot keys, not persistent content identities.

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

The chosen contact goes through choose_contact(index). Default Lua fits raw To,
schedules its bounded byte count times 50 ms and closes the list. Only To's
pending caption work is replaced; Subject/Body keep their deadlines. UTF-8 fitting
and reveals retain whole graphemes. Empty targets keep native zero-rate behavior.
Clear cancels pending text work but leaves the picker open, as in the source.
Pane retirement captures visible committed text and destroys the list. No
unsolicited save, mail dispatch or attachment mutation is introduced.

Hosts stage rows, closure and To animation until a successful typed return.
Failures keep accepted fields/rows, stop editing/provider calls and row movement,
and report the existing localized failure notice without default fallback.
Custom providers may reorder/subset contacts, change labels, suppress selection
or choose replacement To text through the same API.

Existing engine-created state limits missions to 256 and contacts to 127 bytes.
Rows retain native unclamped positions without added scrolling; long lists can
extend outside the viewport. Base 0.56.0/runtime v56 version the new hosts/export.
Dependencies, toolchains, Lua numeric patches and saved fields/schema/wire
versions stay fixed. v55 records need prior runtime/content; translation-only
contributions retain gameplay identity. See the
[pack API](../CONTENT_PACKS.md#implemented-m13c1-address-picker).

## Verification boundary

[Authored checks](../../tests/mail_address_book.cpp) cover geometry, duplicate/
snapshot order, movement deadlines, empty/toggle behavior, selected/default/custom
outcomes, sibling reveals, translation, failed publication and scoped teardown.
Fixtures use no retail assets. [historical slice log](../STATUS.md#historical-checks) records terminal
build/test/install results. Native visual/audio parity, OS-level IME usability,
retail playthrough and other-platform execution remain separate acceptance work.
