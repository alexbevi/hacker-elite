# Composer file picker

The [composer](../content/runtime.md#mail-composer) lists the gateway's
[sparse file bank](file-banks.md) and attaches a copy to the draft.

<a id="t10a-copied-data-attachment-2026-11-12"></a>

## Copied Data attachment

Fresh exact-path reads of /Linux/uplink.bin.x86 reverified
SendMailInterface::ToggleFileList 0x0807e3e0 and AttachFileClick 0x0807e990 under
the reference identity below, with saved revision 1792877132011:770c9b27:3 and
unsaved false. The picker visits sparse file-array indices, including non-program
Data. On release it captures visible fields, selects the first current raw-title
match, clones all Data metadata, marks changed and closes the picker. A missing
match retains the old attachment. No annotations or native execution were performed.

The tutorial exercises Mission Reply with a downloaded file and checks
the draft on reload. Attachment leaves the source, account and mission
untouched. The copy survives deletion of the source. Persisting it is a
standalone extension because native Message serialization omits attached Data.
The copier's internal [Message target](file-copier.md#message-target-reachability)
has no verified stock composer control. Incoming attachments remain unsupported.
See [Send](../content/mail.md#composer-send) for publication.

## Native reference

Read-only recovery on 2026-11-06 verified `/Users/alex/Uplink.gpr`, PID 9614's
Uplink.rep files and exact program `/Linux/uplink.bin.x86`. Language/compiler are
x86:LE:32:default/gcc, base 0x08048000, with 6710 functions, 33 memory blocks and
analyzed=true. Imported metadata and disk SHA-256 agree on
ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
Reads retain revision 1792877132011:770c9b27:3, unsaved false. Manager Doctor has
the known basename/qualified-path mismatch; exact-path MCP reads succeed. No
annotations or native execution were performed.

| Native anchor | Observed contract |
| --- | --- |
| SendMailInterface::FileClick 0x0807e960 | Toggle at the File button's x-130,y. |
| IsVisibleFileList 0x0807d860 | Presence of sendmail_file 0 identifies an open list. |
| ToggleFileList 0x0807e3e0 | Scan GetDataSize/GetDataFile in file-array index order, skipping holes and preserving duplicate titles/versions. Register 120x15 rows. Row i targets y-17*i over i*floor(500/count) ms. Empty No files has no tooltip or AttachFileClick callback. Toggle removes contiguous row registrations. |
| AttachFileClick 0x0807e990 | Capture visible To/Subject/body and PLAYER sender. Scan current file-array indices by raw case-sensitive title. Copy the first matching Data into Message.AttachData and mark changed. Close the list. If no match exists, retain the previous attached Data. |
| DataBank::GetDataFile 0x081128f0 / GetDataSize 0x081119e0 | Read the sparse Data pointer array at this+4. These indices identify files, not memory positions. |
| PutData(Data*,int) 0x081124a0 / PutData(Data*) 0x08112540 | Insert the pointer in the file array, then write its index into the separate memory-placement array at this+0x14 for each occupied block. The second overload finds a placement first. |
| GetMemoryIndex 0x081126c0 | Scan the separate memory array to recover the placement of a file index. |

[Address evidence](mail-address-book.md) records shared movement arithmetic and
composer teardown. File and address lists can coexist. Clear retains their
controls; retirement closes both.

## Source adapter and standalone ownership

The [Lua picker](../../packs/hacker-elite/src/ui/panes/mail_pickers.lua)
chooses order, labels, empty rows, motion and selection actions. The
[adapter](../../src/app/mail_draft_editor.cpp) retains each displayed row's
raw title. It validates the current file bank and prepares the label and
draft copy before publication. Selection captures visible committed fields
and leaves pending reply deadlines intact. A preparation error keeps the
accepted state and reports failure without fallback.

[MailPicker](../../src/ui/mail_picker.cpp) shares prepared text, scoped
controls and linear movement across both lists. Files start at 598,683
with 120x15 rows and -17 spacing. Up to 256 rows extend without clamping
or scrolling. The latest picker draws last. Clear keeps both lists and
each toggle closes only its own. Retirement removes only owned controls.

## Button backgrounds

Read-only Ghidra recovery on 2026-11-16 reverified the reference above at revision
1792877132011:770c9b27:4, unsaved false. ToggleFileList registers button_draw
(0x08054490), button_click (0x08053840) and button_highlight (0x080538b0).
button_draw sets each row's scissor before its background and caption, then
disables scissoring. It selects ButtonNormalA/B, ButtonHighlightedA/B or
ButtonClickedA/B, with A at bottom-left/top-right and B at top-left/bottom-right.
The macOS graphics.dat and Linux patch.dat default themes agree on those colors.
SendMailInterface::Create (0x0807da30) uses the same draw callback for its fixed
labels/footer via the defaults installed by opengl_initialise (0x08051970).

MailPicker and the composer now set the current control's clip before drawing
its background. Previously the preceding caption's clip hid subsequent blue
backgrounds. Picker drawing restores the caller's clip, including after failure.
The mail-files pixel regression reproduces the failure before the fix and checks
every file row's normal/highlight/pressed palette, coexisting address/file lists,
empty rows and composer footer backgrounds with distinct synthetic colors.
These renderer checks and native reads do not establish a native playthrough or
physical-input/audio parity. No rules, catalogs, saved state or runtime API change.

## Verification boundary

[Picker scenarios](../../tests/lua/scenarios/mail_pickers.lua) cover sparse
order, duplicate versions, movement, empty rows, changed or missing files,
retained fields and metadata, sibling pickers, translations and staged failures.
The [replacement composer](../../tests/lua/scenarios/mail_composer.lua) checks
a filtered picker. Synthetic checks leave native audiovisual parity, physical
input, retail playthrough and other platforms unverified.
