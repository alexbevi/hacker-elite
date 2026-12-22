# Composer file picker

Historical composer provider contract. [L1d13](mail-composer.md) moves its
fixed actions, prefill and picker policy into C++; catalogs remain translatable.
The descriptions of the retired provider below are historical.

[T7a1 file-bank recovery](file-banks.md) now specifies the native metadata,
sparse indices and owned-copy requirements for replacing this source adapter.
It also verifies that the native Message serializer omits attached Data;
persisted standalone draft copies require an explicit engine contract.

M13c2 selects retained attachment metadata through desktop.compose. It does not
copy Data, send mail or run a software task.

<a id="t10a-copied-data-attachment-2026-11-12"></a>

## Copied Data attachment

Fresh exact-path reads of /Linux/uplink.bin.x86 reverified
SendMailInterface::ToggleFileList 0x0807e3e0 and AttachFileClick 0x0807e990 under
the reference identity below, with saved revision 1792877132011:770c9b27:3 and
unsaved false. The picker visits sparse file-array indices, including non-program
Data. On release it captures visible fields, selects the first current raw-title
match, clones all Data metadata, marks changed and closes the picker. A missing
match retains the old attachment. No annotations or native execution were performed.

Inspection shows that T7a2 already supplies these owned-copy semantics in the
C++ composer and body-6 draft storage. T9c1 now supplies the real downloaded file.
T10a therefore adds integration coverage rather than another attachment owner:
launch/copy/store the test file, use Mission Reply, select the actual Data in the
picker and preserve recipient/subject/body and all attachment fields on reload.
The attachment owns its value after deletion of the gateway file. Attaching does
not remove the source, debit an account or complete a mission. The existing
mail-files/composer tests cover duplicate-title selection, missing-title retention,
translations, UTF-8 editing and preparation failures.

This is C++ UX and metadata ownership; there is no new Lua behavior/host, catalog,
runtime identity or schema. Standalone draft persistence remains an intentional
extension: native Message serialization omits attached Data. The tutorial uses
the implemented File picker. The copier's internal
[Message target](file-copier.md#message-target-reachability) has no verified stock
composer control. Incoming attachments remain unsupported. Sending/evaluation
remains T10b, and chapter-two observation/acceptance remains T11.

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

The source model stores software title, version, size and memory placement. It
has no native file index or holes. This slice preserves its ascending-slot rows
and lowest-current-slot title match, including duplicate versions. These are
source-model behavior, not proof of native file order. It retains a slot rather
than a copied Data object. If the selected title disappears, the source clears
attachment metadata; native retains the previous copied attachment. Recovering
and representing native file identities, holes and copied attachments remains
separate work. The same distinction corrects the earlier launcher's overly broad
native slot-order claim; no launcher behavior changes here.

Selected desktop.compose Lua owns ordering, empty/toggle presentation, movement
durations and attachment intent. MailComposer captures bounded raw inventory at
each action, retaining the accepted opening snapshot for clicked row keys.
choose_file reads the captured title and resolves it against a fresh current
snapshot. Display labels can be translated or replaced without changing that
lookup. Snapshot indices are transient, never saved.

C++ validates indices, current start slots, labels, phases and effect combinations.
It prepares rows/first draw before publication and commits selection only after
typed return. Selection captures visible committed fields and changes the File
label/slot together. Pending reply reveals keep their deadlines; IME preview is
not stored. There is no automatic save. Failures retain accepted rows and state,
stop provider/edit/motion work and show the existing failure notice without
calling the default rule.

MailPicker now serves both lists, sharing prepared text, scoped registrations
and linear movement. Files start at 598,683 with 120x15 rows and -17 spacing.
The latest opened picker draws last, matching registration/hit order. Clear
keeps both lists; each toggle closes only its own list. Retirement removes owned
identities without removing newer controls that reused a name. Renderer, fonts,
theme and manager outlive the view. It has no session or script authority.

Custom providers can reorder/subset rows, change framing, suppress selection or
choose another current file through the same API. Their choices are extension
behavior, not native parity. The passive empty row follows native registration
rather than the source's generic tooltip. Native positions remain unclamped and
unscrolled under the existing 256-item model limit.

Base 0.57.0/runtime v57 version the hosts/export and rule. Dependencies, Lua
numeric patches, saved fields/schema and wire versions stay fixed. v56 records
need prior runtime/content; translation-only contributions retain gameplay
identity. See the [pack API](../script-boundary.md#accepted-ownership).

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

[Authored checks](../../tests/mail_files.cpp) cover slot order, duplicate versions,
movement, empty/toggle behavior, current/captured lookup, retained fields and
metadata, sibling pickers/reveals, custom/translated outcomes and staged failures.
Existing address/composer/reader/Desktop checks cover shared owners. Fixtures
use no retail assets. Native file-index/copy semantics, visual/audio parity, OS-level IME
usability, retail playthrough and other-platform execution remain acceptance gaps.
