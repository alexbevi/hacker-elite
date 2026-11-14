# C++ Mail composer

L1d13 replaces desktop.compose with fixed C++ preparation in
[MailComposer](../../src/ui/mail_composer.cpp). Editing, IME, caption reveal,
ScrollText, MailPicker and draft storage retain their mechanisms. The
[source comparison](../source-revisions/2026-11-07-cpp-mail-composer.json) records
17 read-only inputs, including pending-at-baseline mail files. No source
implementation was imported.

## Native reference

Read-only recovery on 2026-11-07 verified `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base 0x08048000, 6710 functions,
33 blocks, analyzed and idle. Imported and disk SHA-256 agree on
ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
Function reads retain saved revision 1792877132011:770c9b27:3, unsaved false.
Manager status/instances identify Ghidra 12.2, MCP 7.0.0 and PID 9614. Doctor
retains the basename/qualified-program mismatch; exact-path reads work.
No annotations, repairs or native execution were performed.

| Qualified anchor | Recovered contract |
| --- | --- |
| SendMailInterface::Create 0x0807da30 | SEND MAIL, editable To/Subject/body, File and Close/Clear/Send. Editable registration order is To, Subject, body. |
| SendMailInterface::Update 0x0807d880 | When changed and visible, copy retained global Message fields and attachment caption, then clear changed. |
| SendMailInterface::Remove 0x0807e7d0 | Capture visible fields before removing controls, body and pickers. |
| SendMailInterface::ClearClick 0x0807d7b0 / Message::Message 0x08163530 | Destroy/recreate Message, initializing fields to one space and Data pointer to null; request refresh. |
| SendMailInterface::TitleClick 0x0807e050 | Close to local-none. |
| SendMailInterface::SendClick 0x0807dee0 | Capture captions, truncate To to 127 bytes, use PLAYER sender, send, recreate Message and close. Dispatch remains unsupported here. |
| SendMailInterface::ToClick 0x0807e3b0 / IsVisibleAddressBook 0x0807d840 / ToggleAddressBook 0x0807e090 | Toggle contacts at To x-150,y. Mission list order and duplicates remain. Rows are 140x15, spacing +20, duration i*floor(500/count) ms. No contacts is passive with an empty tooltip. |
| SendMailInterface::AddressClick 0x0807e370 | Schedule the selected caption into To with default duration, then close only the address list. |
| SendMailInterface::FileClick 0x0807e960 / IsVisibleFileList 0x0807d860 / ToggleFileList 0x0807e3e0 | Toggle files at File x-130,y. Scan sparse file indices, skip holes and preserve duplicate titles. Rows are 120x15, spacing -17 and the same integer fan pacing. No files is passive with an empty tooltip. |
| SendMailInterface::AttachFileClick 0x0807e990 | Capture visible fields, scan fresh sparse files by case-sensitive raw title, copy the first matching Data and close the list. A missing match retains previous attached Data. |
| EmailInterface::EmailReply 0x080667c0 | Open composer ID 11, refresh retained fields, then animate sender over 1 ms, RE your email with default duration and the quoted original subject over 1000 ms. The stale-pointer branch continues after close; retain the source's safe return. |
| EclRegisterCaptionChange 0x08178780 / 0x08178710 | Default duration is target byte length times 50 ms; explicit duration delegates to animation. |
| EclRegisterAnimation 0x08178450 / EclUpdateAllAnimations 0x08178a20 | Replace old caption requests, copy target, enforce at least 1 ms, store float rate and update prefixes/final text. Zero-rate empty targets never write. |
| EclRegisterMovement 0x081788e0 / 0x08178870 | Delegate linear movement to the shared animation mechanism. Existing float-velocity/truncation recovery remains in the address evidence. |
| textbutton_keypress 0x08054280 / keyboard 0x08050e80 | Byte editing, Escape clears, Backspace removes, Return appends LF, Tab follows editable order and backtick is reserved. No Return-to-Send binding. |

[Caption evidence](field-captions.md) retains the disassembly establishing float
clock/rate arithmetic. [Address evidence](mail-address-book.md) retains movement
arithmetic; [file evidence](mail-files.md) establishes native sparse file indices
versus memory placement. This slice reuses those mechanisms without claiming a
new native animation-speed option or file-data model.

## Standalone mapping and adapters

C++ prepares fixed base-qualified labels/tooltips, initial fields, attachment
caption, action outcomes and picker rows. All existing desktop.compose and
reply catalog IDs remain. Frozen translations do not require a behavior provider
and never become recipient, raw file-title, button or saved-state identities.

SessionDraft replaces global Message. Clear publishes native single-space fields
and cleared attachment metadata immediately instead of changed-refresh. Fresh
session empty initialization remains. Close/replacement and normal save hooks
capture visible committed fields. IME previews and full pending targets never
enter the saved draft; failed saves retain live editing for retry. No new saved
field, schema, wire version or automatic save is introduced.

The existing UTF-8 editor extends native byte editing with whole-grapheme limits,
Backspace and reveal, input-owner stamping and isolated IME preview/commit.
To/Subject remain bounded to 127 bytes and body to 32768 bytes. Reply fits targets
before scheduling To at 1 ms, Subject at fitted byte length times 50 ms and Body
at 1000 ms. Empty targets do not overwrite accepted text. Typing does not cancel
pending work; pause does not stop reveals. Contact selection replaces only To's
deadline. Clear and failure stop pending captions. Native rasterization,
physical IME usability and full language fit are separate acceptance questions.

Contact rows retain captured mission order and duplicates. T7a2 replaces the
source file adapter with sparse file-array order and owned FileData. Selection
uses the captured raw title against fresh inventory, copying the first current
match; a missing match retains the previous attachment. T10a's
[copied-file integration](mail-files.md#t10a-copied-data-attachment-2026-11-12)
verifies the actual download, mission reply, picker and saved draft path.
Incoming attachments and outgoing dispatch remain separate work.

Both pickers coexist; the newest draws last and receives overlapping hits last.
Clear leaves them open. Native row geometry and fan pacing remain under the
existing 256-item model bounds, without scrolling or viewport clamping. Labels
and tooltips preflight before registration; initial draw precedes publication.
Scoped controls and noncopyable action guards preserve rollback and teardown.
Registration or preparation failure retains accepted fields/rows, stops input,
captions and movement, discards pending effects and reports once. Start/prefill
failure propagates to Desktop preparation, preserving the accepted reader/draft.

Retired: desktop.compose, scripts/desktop_compose.lua, five exports and 29 hosts.
The shared desktop-compose-v1 flag remains for Desktop navigation's composer_open,
open_composer and open_reply; it grants no composer provider API. Base
0.87.0/runtime v87 leave twelve providers: four game rules/data, six pending C++
controllers/services and two mixed cases. v86 saves reject unchanged without a
converter. Catalog-only contributions preserve gameplay identity. Sending,
delivery and mission rules remain unsupported; no new game-rule API is added.

## Verification boundary

[Composer contracts](../../tests/mail_composer.cpp) retain editing/UTF-8 limits,
IME/focus/input handoff, draft capture, independent reply deadlines, empty targets,
typed overwrite, attachment retention, Clear/Send, save hooks and cancellation.
Real label/tooltip/send/reply failures replace obsolete composer VM cases.
Registration loss checks input shutdown, frozen work and foreign control survival.

[Address](../../tests/mail_address_book.cpp) and [file](../../tests/mail_files.cpp)
contracts retain order/duplicates, fan motion, paused updates, captured/current
identity, empty/toggle behavior, sibling lists/reveals and teardown. Translation
files changed after ContentSet load do not change their accepted text. Combining
translations preserve raw selection and gameplay identity. Failed row/tooltip,
recipient or attachment-label preparation retains accepted rows and state.

[The composer driver](../../tests/mail_composer.py) also checks app startup/close
and retired-target rejection with/without the legacy navigation flag, preserving
disposable profiles/preferences. [historical slice log](../STATUS.md#historical-checks) records actual
build, renderer, install, compatibility and static results. Synthetic checks do
not establish native interactive/full-retail, all-font/resolution/GL, physical
input/IME, audible or whole-language parity. Linux/GCC, Windows/MSVC and hosted
jobs require separate execution. Recurring custom gameplay acceptance remains open.
