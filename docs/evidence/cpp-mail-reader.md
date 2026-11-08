# C++ Mail reader

L1d12 replaces desktop.mail with [MailReader](../../src/ui/mail_reader.cpp).
C++ owns framing, headers, identity polling and Close/Delete/Reply. Catalogs and
producer-stamped SessionText keep text authority. [Source comparison](../source-revisions/2026-11-07-cpp-mail-reader.json)
records eleven read-only inputs; no source implementation was imported.

## Native reference

Read-only recovery on 2026-11-07 verified `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base 0x08048000, 6710 functions,
33 blocks, analyzed and idle. Imported and disk SHA-256 agree on
ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
Function reads retain saved revision 1792877132011:770c9b27:3, unsaved false.
Manager status/instances identify Ghidra 12.2, MCP 7.0.0 and PID 9614. Doctor
retains the basename/qualified-program mismatch; exact-path reads work. No
annotations, repairs or native execution were performed.

| Qualified anchor | Recovered contract |
| --- | --- |
| HUDInterface::EmailClick 0x0806bf90 / LocalInterface::RunScreen 0x08079ad0 | Missing slots reject; selected icon closes the local pane, another opens local ID 8. Local retirement updates selection; local-none requests close.wav. |
| EmailInterface::SetMessage 0x08065a60 | Capture index and current message pointer. |
| EmailInterface::Create 0x08065af0 | EMAIL panel, passive sender/date/subject headers with 100 ms reveals, read-only scrolling body and Close/Reply/Delete. Links use list order and full computer names. Codes use paired BTree key/value arrays. |
| EmailInterface::Update 0x080658a0 | Poll only when host time exceeds last+1. A different pointer at the captured index closes the pane. |
| EmailInterface::EmailClose 0x08065950 / TitleClick 0x08065990 | Close to local-none without deleting mail. |
| EmailInterface::EmailDelete 0x08066670 | Compare live index/pointer; destroy/remove only a match, then close. |
| EmailInterface::EmailReply 0x080667c0 | Prepare sender, RE your email and quoted subject; open composer ID 11 and animate its fields. The invalid-pointer branch continues after close; retain the source's safe return. |
| create_stextbox 0x08054d30 / draw_stextbox 0x08054920 | Text width is outer width-16; rightmost 15 pixels hold scrollbar. Window is height/15. Reference range uses outer-width wrapped lines+2, or fallback 15. Draw clipped at x+10,y+10 with 15-pixel baselines. |
| stextbox_scroll 0x08052b70 / remove_stextbox 0x08052c00 | Dirty on scroll; remove text and scrollbar on teardown. |
| textbox_draw 0x080551e0 / Date::GetShortString 0x08121b40 | Clipped gradient headers; two-digit HH:MM with unpadded day/month/year. |
| BTree<char*>::ConvertIndexToDArray 0x08059a60 / RecursiveConvertIndexToDArray 0x080599e0 | Append the current node's key, recurse left, then traverse right. This is root/left/right order, not an address sort. |
| BTree<char*>::ConvertToDArray 0x08059b30 / RecursiveConvertToDArray 0x08059ab0 | Use the same traversal for values, pairing them with the key array. |

The new helper reads qualify earlier references to an address-keyed BTree.
Its conversion does not promise lexicographic display order. The existing source
and standalone adapters sort code addresses by unsigned bytes. This slice keeps
that accepted behavior; native tree topology/insertion order needs a separate
message-data contract. A sorted-code fixture proves the adapter only.

The [prior record](mail-reader.md) retains native invalid-code fallback, input,
geometry and localization limits. Invalid-code native fallback indexes the links
list; the source correction uses the code's own address. Validated standalone
messages require known link/code hosts. Incoming Data attachments have no saved
standalone representation. Index/ID plus copied values replace native pointers;
integral UI seconds and the source pause gate replace host time().

## Standalone mapping

MailReader prepares fixed base-qualified controls, tooltips, header patterns,
scroll tips, body sections and reply framing. Twenty-three existing reader IDs,
the two reply IDs and calendar.short remain. Captured SessionText resolves under
its saved producer authority; copied host lookup distinguishes an absent host
from an empty resolved name. Labels and headers preflight before registration;
ScrollText and first draw prepare before Desktop retires the accepted local pane
and acknowledges notification selection.

Header reveals run for 100 ms, including game pause. Poll immediately once, then
only after unsigned integral UI-second elapsed exceeds one, while unpaused.
Reference English wrapping/range and shaped Unicode line spacing/range retain
their mechanisms. Full body output remains bounded to 65536 bytes; headers clip
overflow. Translation files changed after ContentSet load do not alter the view.

Close and stale actions request retirement without erasing. Delete checks the
captured slot/ID immediately before erasing that entry and requests close. Existing
record serialization persists it at the next normal save; reading/deleting does
not save by itself. Reply prepares strict UTF-8 fields, each at most 65536 bytes,
and rechecks identity before publishing a pending request. Desktop and the
selected composer still preflight before replacing the reader or retained draft.
Attachment retention, prefill timing and editing remain composer responsibilities.

Reader preparation/registration failure retains accepted controls, freezes header
updates/polling, discards pending actions and reports once. A composer handoff
failure stays with Desktop/composer and preserves the reader/draft. Modal-delayed
close and cancellation retain scoped ownership, including reused controls.

Retired: desktop.mail, scripts/desktop_mail.lua, three exports and sixteen reader
hosts. The shared desktop-mail-v1 flag still grants Desktop navigation's open_mail
host; it grants no reader API. Base 0.86.0/runtime v86 mark the removal. Thirteen
providers remain: four game rules/data, seven pending C++ controllers/services and
two mixed cases. v85 saves reject unchanged; no converter, saved field/schema,
wire version, provider state or game rule is added. Translation-only contributions
preserve current gameplay identity. Delivery and mission rules remain separate.

## Verification boundary

[Contracts](../../tests/mail_reader.cpp) retain default headers/body framing,
scrolling, copied message identity, polling/pause, stale actions, deletion/record
round-trip, reply handoff, local/map/modal ownership and cancellation. Real text,
tooltip, body-limit and reply-limit/glyph failures replace obsolete VM cases.
Registration loss checks frozen updates, error-once behavior and foreign controls.
Frozen combining translations check grapheme reveal during pause and raw-ID Delete.

[The driver](../../tests/mail_reader.py) also checks built/installed startup/close
and retired-target rejection with/without the legacy navigation flag, preserving
disposable profiles/preferences. [PROGRESS](../../PROGRESS.md) records actual
build/render/install, prior-v85 compatibility and static checks. Synthetic checks
do not establish native interactive/full-retail, all-font/resolution/GL, physical
input/IME, audible or whole-language parity. Linux/GCC, Windows/MSVC and hosted
jobs require separate execution. Recurring custom gameplay acceptance remains open.
