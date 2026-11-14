# Retained mail composer

Historical composer provider contract. [L1d13](cpp-mail-composer.md) moves its
fixed actions, prefill and picker policy into C++; catalogs remain translatable.
Desktop navigation is still pending retirement.

M13b1 opens the New Mail pane, edits and retains its committed draft. Reply
prefill is M13b2 and pickers are M13c. Sending/data transfer remain unsupported.

## Native reference

Read-only recovery on 2026-11-06 verified `/Users/alex/Uplink.gpr` through manager
status/instances, PID 9614's Uplink.rep files and MCP project information. Exact
program `/Linux/uplink.bin.x86` is x86:LE:32:default/gcc at 0x08048000, with 6710
functions and 33 memory blocks. Imported metadata and disk SHA-256 agree on
ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
Reads retain revision 1792877132011:770c9b27:3, unsaved false. Doctor retains the
known basename/qualified-path mismatch; exact-path MCP reads work. No native
execution or annotations were performed.

| Native anchor | Observed contract |
| --- | --- |
| SendMailInterface::Create 0x0807da30 | Register SEND MAIL, To/Subject/body, File and Close/Clear/Send controls. Editable order is To, Subject, body. Mark changed for refresh. |
| SendMailInterface::Update 0x0807d880 | When changed and visible, copy global Message To/Subject/body to captions, resolve attachment title or None attached, then clear changed. |
| SendMailInterface::Remove 0x0807e7d0 | Capture visible captions into the global message before removing controls, text box and pickers. |
| ClearClick 0x0807d7b0 | Delete/recreate the global message and mark changed. |
| Message::Message 0x08163530 | Initialize To, From, Subject and Body to one space, attachment data pointer to null, and date through its constructor. |
| TitleClick 0x0807e050 | Close through LocalInterface::RunScreen with local-none. |
| SendClick 0x0807dee0 | Truncate To at 127 bytes, capture captions/from PLAYER, invoke Message::Send, replace the message and close. Dispatch is outside this slice. |
| textbutton_keypress 0x08054280 | Byte Backspace, Escape clears, Return appends LF, other input appends. |
| keyboard 0x08050e80 | Escape reaches the editable first; Tab follows global editable order. Backtick is reserved for screenshots. Return first checks the remote binding, then appends LF to the highlighted editable. There is no Return-to-Send binding. |

M13a's [reader evidence](mail-reader.md) records the shared native scrolling and
header drawing anchors. Reply's separate native trigger is EmailReply 0x080667c0;
it is not wired by M13b1.

## Source comparison and adapters

[Fourteen reference paths](../source-revisions/2026-11-06-mail-composer.json)
identify the current composer, shared text/input, local/Desktop, model, menu
save hooks and tests at clean source revision
46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. This includes current bytes of files
pending in the initial inventory. The source checkout remains unchanged.

The source uses SessionDraft instead of native global Message, captures visible
captions on retirement/save, updates its editable scrollbar range as text grows,
and reports Send unavailable. Its Clear briefly resets core fields to empty
while publishing one-space captions. Standalone publishes the native one-space
values and cleared attachment together. Existing fresh-session empty draft
initialization remains unchanged. This immediate update is an explicit source
adapter to native changed-refresh, not a recovered native timing claim.

The file caption resolves the retained slot using SessionGateway::findSoftwareAt:
any slot within a software item's occupied range identifies that item. It does
not copy file data. Reply, pickers, mission detail and dispatch are excluded.

Native byte editing becomes append-only UTF-8/grapheme-safe editing and IME
preview/commit. Header English wrapping/clips retain the reference path; measured
Unicode layouts and body ranges keep wrapped translated text reachable. Body
range refresh follows the source adapter. These are localization mechanisms,
not native Unicode or rasterization claims. To/Subject remain bounded to 127
bytes and body to 32768 bytes. Typed control characters except LF, DEL and the
reserved backtick reject without modifying committed text.

## Standalone mapping

[MailComposer](../../src/ui/mail_composer.cpp) owns a transient selected
org.hackerelite.base:desktop.compose instance, scoped labels/fields and editable
ScrollText. Lua start restores copied fields/attachment presentation; activate
selects close, native Clear or explicit unavailable notices. Catalogs hold 23
new desktop.compose. IDs. Raw user text is never interpreted as a catalog ID.
The [pack guide](../CONTENT_PACKS.md#implemented-m13b1-retained-composer) defines
host phases, action publication and custom-provider limits.

Desktop prepares/draws a replacement before capturing and retiring the current
composer. New Mail toggles the pane; local/mail/map/layout replacement captures
committed captions. Frontend captures before autosave, logoff and exit. Failed
save retains live editing for retry. SessionDraft remains the persisted owner;
no new saved fields, schema or unsolicited save is introduced.

WrappedText shares retained layout, caret and IME decorations. ScrollText keeps
committed layout/range separate from preview, restoring without relayout on
cancel. TextInputOwner stamps the active editor on the SDL window so an old
editor's cancellation/destruction cannot stop or clear a replacement editor's
input. Window and shared services outlive editors on the main thread.

Start/action preparation and typed return precede publication. A failed custom
action retains committed fields/metadata, stops editing and provider calls, and
reports failure without default fallback. The engine scrollbar may still scroll
the accepted text. Custom providers can suppress/reset fields but cannot assign
arbitrary attachment slots or dispatch mail through these hosts.

Base 0.54.0/runtime v54 version the rule/hosts. Dependencies, toolchains, Lua
numeric patches and saved schema/wire versions stay fixed. v53 records need
prior runtime/content; translation-only contributions retain gameplay identity.

## Verification boundary

[Composer checks](../../tests/mail_composer.cpp) cover editing/UTF-8 bounds,
IME preview/cancel/commit, focus/input handoff, occupied attachment slots, Clear,
local replacement, record round-trip, selected custom providers and failed
publication/cancellation. [Desktop checks](../../tests/desktop.cpp) capture visible
fields before real frontend autosave, exit and failed-logoff retry. Fixtures are
authored and use no retail assets. [historical slice log](../STATUS.md#historical-checks) records terminal
build/test/install results and platform scope. Native visual/audio parity,
retail playthrough, OS-level IME usability and other-platform execution remain
separate acceptance work.
