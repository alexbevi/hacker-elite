# Mail reader

The [pack reader](../content/runtime.md#mail-reader) follows the native
message layout and checks the captured slot before acting.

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
Standalone uses the code's own address instead;
validated standalone messages already require all link/code addresses to exist.
The public host API distinguishes host presence from an empty display name.
Incoming Data attachments have no standalone saved representation and are omitted.

## Standalone mapping

Desktop prepares the reader before replacing the current pane.
[Lua](../../packs/hacker-elite/src/ui/panes/mail_reader.lua) builds headers,
appends links in message order and sorts codes by unsigned address bytes.
Equal addresses retain message order. The [adapter](../../src/app/notification_document.cpp)
checks the captured index and ID before deletion or [reply](mail-reply.md).
Reading alone leaves the saved message unchanged.

English reference text keeps native wrapping, fixed range, baselines and clips.
Unicode text uses the retained shaping/fallback system, its measured line height
and actual wrapped range so translated lines remain reachable. Headers preserve
clipped overflow. Body preparation is bounded to 65536 bytes and rejects an
unbreakable shaped line outside its text region. This is a localization layout
contract, not native layout parity.

Catalogs own reader labels. Saved sender, subject and body retain their text
producer.

## Verification boundary

[Lua scenarios](../../tests/lua/scenarios/mail_reader.lua) and the
[host checks](../../tests/mail_reader.cpp) cover reader opening/replacement,
headers, body sections, scrolling, identity polling, deletion/record round-trip,
translation, failed publication and scoped cancellation.

The reader checks do not establish visual, audible or physical-input parity.
See the [mail contract](../content/mail.md) for sending and attachment handling.

## Additional native disassembly

EmailInterface::Create 0x08065af0 registers footer controls with ordinary
EclRegisterButton. EclRegisterButtonCallback 0x08179510 replaces only mouse-up;
the default themed draw, hover and press callbacks remain. Pressed drawing takes
precedence and requests mouseclick.wav. Footer controls therefore retain native
backgrounds and pointer feedback.
