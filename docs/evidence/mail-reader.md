# Mail reader

Historical M13a reader provider. [L1d12](cpp-mail-reader.md) replaces it with C++
and qualifies native BTree order separately from the retained source byte sort.

M13a opens an existing message through the selected desktop.mail provider. Close
preserves it; Delete removes only the captured live entry. Reply is an explicit
pending-composer boundary until M13b. Sending and attachments do not execute.

## Native reference

Read-only recovery on 2026-11-06 verified `/Users/alex/Uplink.gpr` through manager
status/instances, PID 9614's Uplink.rep files and MCP project information. Exact
program `/Linux/uplink.bin.x86` is x86:LE:32:default/gcc at 0x08048000, with 6710
functions and 33 memory blocks. Imported executable metadata and disk SHA-256
agree on ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
Reads retain revision 1792877132011:770c9b27:3, unsaved false. Doctor retains the
known basename/qualified-path mismatch; exact-path MCP reads work. No annotations
or native execution were performed.

| Native anchor | Observed contract |
| --- | --- |
| HUDInterface::EmailClick 0x0806bf90 | Reject/remove an absent slot; selected icon closes the local pane, another opens native local ID 8. |
| LocalInterface::RunScreen 0x08079ad0 | Retire the old local owner, update the selector and construct ID 8. Local-none requests close.wav. |
| EmailInterface::SetMessage 0x08065a60 | Capture the index and the current message pointer. |
| EmailInterface::Create 0x08065af0 | EMAIL panel, passive sender/date/subject headers with 100 ms reveals, scrolling body and Close/Reply/Delete footer. Append links in list order and codes through the address-keyed BTree. Resolve full computer names. |
| EmailInterface::Update 0x080658a0 | Poll when time() exceeds last+1; a different message pointer at the captured index closes the reader. |
| EmailClose 0x08065950 / TitleClick 0x08065990 | Close to local-none without removing the message. |
| EmailDelete 0x08066670 | Compare the live index's pointer, destroy/remove only a match, then close. |
| EmailReply 0x080667c0 | Prepare sender and RE your email text, open local ID 11, animate composer fields. The invalid-pointer branch continues after closing; the source adapter returns safely instead. |
| create_stextbox 0x08054d30 | Text width is outer width-16; scrollbar is the rightmost 15 pixels. Window is height/15. Range is outer-width wrapped lines+2 when text exceeds four bytes and the result exceeds three, otherwise 15. |
| draw_stextbox 0x08054920 | Wrap at text width, clip to the box, begin at x+10,y+10 and advance 15 pixels. Include the final baseline at (height-10)/15. Use existing gradients and hover/press border. |
| stextbox_scroll 0x08052b70 / remove_stextbox 0x08052c00 | Scrolling dirties the text; teardown removes text and scrollbar. |
| textbox_draw 0x080551e0 / Date::GetShortString 0x08121b40 | Clipped gradient headers; HH:MM, D-M-Y with two-digit time and unpadded day/month. |

The native invalid-code branch incorrectly indexes the separate links list.
The ScummVM adapter uses the code's own address. Standalone keeps that correction;
validated standalone messages already require all link/code addresses to exist.
The public host API distinguishes host presence from an empty display name.
Incoming Data attachments have no standalone saved representation and are omitted.

## Standalone mapping

[Source comparison](../source-revisions/2026-11-06-mail-reader.json) records the
reader, shared text, local/HUD/Desktop, model and focused test references at clean
source revision 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. It includes current bytes
of files pending in the initial inventory. Composer/pickers, mission detail,
autosave and exit changes are not adopted here. Original notices remain in
[MailReader](../../src/ui/mail_reader.cpp) and [ScrollText](../../src/ui/scroll_text.cpp).

Desktop prepares the selected reader and its first draw before retiring the old
local pane and acknowledging notification selection. The reader owns copied mail
and host values, a BehaviorInstance, scoped controls, caption reveals and a
read-only ScrollText. Remote pages, software menus and pending dialler remain
separate owners. Map expansion/layout/local replacement retire the reader through
the existing local-pane contract. Shared input is dispatched once.

Default Lua owns header/body framing, raw-address byte ordering independent of host locale,
reveal durations, poll
interval and action intent. C++ resolves SessionText through its stamped producer,
provides bounded copied values and the existing game calendar, prepares text,
checks live owner/index/ID, and publishes validated deletion after typed return.
Index plus persistent ID replaces native pointer identity. Polling uses integral
UI seconds instead of host time(), under the source's unpaused local-update gate.
Header reveals continue while paused. No read/unread field or unsolicited save
is added; existing record serialization persists the message list.

English reference text keeps native wrapping, fixed range, baselines and clips.
Unicode text uses the retained shaping/fallback system, its measured line height
and actual wrapped range so translated lines remain reachable. Headers preserve
clipped overflow. Body preparation is bounded to 65536 bytes and rejects an
unbreakable shaped line outside its text region. This is a localization layout
contract, not native layout parity.

New display framing belongs to catalogs; calendar.short is reused. Source mail
sender/subject/body and host names remain SessionText references under their
original producer authority. Custom desktop.mail providers may change framing,
poll timing or suppress/replace action policy, but cannot delete another entry.
Failures retain the accepted pane, stop captions/polling and discard pending
mutation/close/notice without calling the default provider.

Base 0.53.0/runtime v53 version the new behavior/hosts. No dependency, Lua numeric
patch, saved field/schema or wire version changes. v52 records need their prior
runtime/content; catalog-only contributions preserve gameplay identity. The
[pack guide](../CONTENT_PACKS.md#implemented-m13a-mail-reader) defines the new API.

## Verification boundary

[Authored checks](../../tests/mail_reader.cpp) cover reader opening/replacement,
headers, body sections, scrolling, identity polling, deletion/record round-trip,
custom providers, translation, failed publication and scoped cancellation.
[historical slice log](../STATUS.md#historical-checks) records terminal build/test/install results.
Native visual/audio parity, retail playthrough and other-platform execution
remain separate. Composer/reply handoff, pickers, sending and incoming attached
data remain later slices.
