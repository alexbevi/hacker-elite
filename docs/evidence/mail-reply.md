# Reply prefill

Historical provider contract. [L1d12](cpp-mail-reader.md) moves reader actions
to C++ and [L1d13](cpp-mail-composer.md) moves composer prefill. Catalogs remain
translatable; Desktop navigation remains pending retirement.

M13b2 hands a current reader's Reply action to the selected composer and reveals
editable prefill. The original message and retained attachment survive. Pickers,
recipient routing, sending and data transfer remain separate work.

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

[Twelve reference paths](../source-revisions/2026-11-06-mail-reply.json) identify
current reader/composer, Desktop/local ownership, caption implementation, scroll
text and focused tests at clean source revision
46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. This includes current bytes of mail files
pending in the initial inventory. Source composeMail truncates To/Subject/body
at the editor byte limits, then schedules 1 ms/default/1000 ms reveals. The
original source remains unchanged. Pickers, dispatch and missions are excluded.

Selected desktop.mail Lua resolves the captured sender/subject through saved
SessionText producer authority. Catalog IDs desktop.mail.reply.subject and
.reply.body hold new localized framing; the body formatter receives named value
containing the original subject. Literal quote escaping is a MessageFormat
concern. Existing unavailable-reply IDs remain available to custom providers but
the default rule no longer uses them.

The reader stages a MailPrefill only during a live activate call and checks
current identity again after typed return. Desktop carries that request through
selected desktop.navigation mail/reply and its open_reply host. It validates
identity again before constructing the selected composer. Its start and prefill
exports, controls and first draw prepare before the reader retires. A failed
reader, navigation or composer phase cannot publish a partial handoff or call a
default fallback. Normal selected-provider failure handling owns the notice.

Composer prefill receives copied raw To/Subject/body strings. Default Lua chooses
1 ms, bounded subject byte count times 50 ms, and 1000 ms. Host animate truncates targets
at whole graphemes within existing 127/127/32768-byte limits, validates full target
layouts and stages per-field CaptionReveal work. It publishes that work only
after typed return. A custom composer can suppress fields, replace values or
change duration through the same API. No callback or attachment mutation is
exposed by prefill.

Updates preserve native overwrite semantics: typing does not cancel a pending
reveal, while completion stops future overwrites. Empty targets never overwrite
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

Base 0.55.0/runtime v55 version hosts, composer exports and default policy.
Dependencies, toolchains, Lua numeric patches and saved fields/schema/wire
versions stay fixed. v54 records need their prior runtime/content. Translation-only
contributions preserve gameplay identity. See the
[pack API](../CONTENT_PACKS.md#implemented-m13b2-reply-prefill).

## Verification boundary

[Reader checks](../../tests/mail_reader.cpp) cover current/stale identities,
selected suppression and failed reply publication. [Composer checks](../../tests/mail_composer.cpp)
cover independent native deadlines, typed overwrite/completion, partial storage,
attachment retention, Clear/retirement, custom consumer/navigation errors and
localized framing/truncation. Fixtures are authored without retail assets.
[historical slice log](../STATUS.md#historical-checks) records terminal results. Native visual/audio parity,
OS-level IME usability, retail playthrough and other-platform execution remain
separate acceptance work.
