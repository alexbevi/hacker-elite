# Reply prefill

The [pack reader](../content/runtime.md#mail-reader) prepares a reply for
the [composer](mail-composer.md). The original message and retained attachment
survive the handoff.

## Native reference

Read-only recovery on 2026-11-06 verified `/Users/alex/Uplink.gpr` through manager
status/instances, PID 9614's Uplink.rep files and MCP project information. Exact
program `/Linux/uplink.bin.x86` is x86:LE:32:default/gcc at 0x08048000, with 6710
functions and 33 memory blocks. Imported metadata and disk SHA-256 agree on
ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
Program Information reports analyzed=true. Reads retain revision
1792877132011:770c9b27:3, unsaved false. Doctor still reports its known
basename/qualified-path mismatch; exact-path MCP reads succeed. No annotations
or native execution were performed.

| Native anchor | Observed contract |
| --- | --- |
| EmailInterface::EmailReply 0x080667c0 | Compare the captured slot's message pointer; mismatch requests close. Copy sender before opening local ID 11. Build subject RE your email and body RE your email, LF, single-quoted original subject and two LFs. The original body is not quoted. Force local refresh, then schedule To for 1 ms, Subject with default duration and Body for 1000 ms. |
| EclRegisterCaptionChange 0x08178780 | Default duration is strlen(target) times 50 ms. The 13-byte English subject takes 650 ms. |
| EclRegisterCaptionChange 0x08178710 | Explicit duration delegates to animation for the named existing control. |
| EclRegisterAnimation 0x08178450 | Copy target bytes, remove old caption requests, retain current caption until update, enforce a minimum 1 ms interval and store a float rate. Native faster-animation options can scale duration. |
| EclUpdateAllAnimations 0x08178a20 | Assign intermediate prefixes or final target, then remove finished work. Empty targets have zero rate and never assign text. Typing edits captions without canceling pending work. |
| SendMailInterface::Update 0x0807d880 | Populate the composer from the retained global Message and attachment before the reply reveals. |

Native mismatch handling continues through a retired reader after requesting
close. Standalone keeps the source's safe return, using captured index/ID rather
than borrowed pointer identity. [Existing caption evidence](field-captions.md)
records the disassembly that establishes float clock/rate arithmetic; the same
CaptionReveal mechanism is reused here. Native global animation speed/options
are not newly implemented by this slice.

## Source comparison and mapping

The reader resolves the original subject through the saved text producer.
Lua selects `desktop.mail.reply.subject` and `desktop.mail.reply.body`.
The body template receives the localized subject as the named argument
`value`. The captured [raw sender](../content/mail.md#raw-sender-facts)
supplies the recipient.

The notification adapter checks the captured slot and message ID before formatting a
reply and again when handing it to Desktop. Desktop rechecks the message
before constructing the composer. It prepares the controls and first draw
before retiring the reader, so a failed handoff leaves the reader in place.

MailComposer fits each target at whole graphemes within the existing
127/127/32768-byte limits and validates the layout. The [Lua composer](../content/runtime.md#mail-composer)
requests reveals of 1 ms on To, 50 ms per fitted subject byte and 1000 ms on Body.

Typing during a reveal leaves the pending animation active, as in the native
composer. Completion stops future overwrites. Empty targets never overwrite
edits. Reveals continue while the session is paused. Clear/explicit replacement,
provider failure, cancellation and teardown stop pending work. Prepared prefix
updates publish body before headers so a body-layout failure retains accepted
committed fields. Overwriting a composing field cancels its IME preview.

Unicode targets reveal whole graphemes and truncate at grapheme boundaries,
including a combining sequence crossing a byte limit. Subject duration retains
native byte-count timing. These are explicit Unicode mechanisms, not native
Unicode support. Full target validation does not prove every font/layout or
allocation failure path has been exercised.

Only visible committed prefixes enter SessionDraft during storage or pane
retirement; neither action finishes the animation. Reopening restores that saved
partial value without rescheduling. Editable draft strings remain raw text in
the language used when composed. Changing locale does not retranslate them, and
prefill text does not establish recipient routing identity. Existing attachment
metadata survives Reply; the original mail is not deleted.

## Verification boundary

[Reader scenarios](../../tests/lua/scenarios/mail_reader.lua) cover current
and stale identities, replacement templates and failed reply publication.
[Composer scenarios](../../tests/lua/scenarios/mail_composer.lua) cover reveal deadlines,
editing, partial storage, retained attachments and localized truncation.
Synthetic fixtures leave native audiovisual parity, OS-level IME usability
and retail playthrough unverified.
