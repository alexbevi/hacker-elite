# Checked retirement storage

M7b1 supplies the storage operation before selected confirmation/UI binding in
M7b2. It copies opaque bytes; it neither interprets a save nor enables Retire in
the application. Only disposable fixtures were retired during these checks.

## Native contract

Read-only Ghidra queries verified project `/Users/alex/Uplink.gpr`, program
`/Linux/uplink.bin.x86`, language `x86:LE:32:default`, gcc, base `0x08048000`,
6,710 analyzed functions and imported SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Saved revision `1792877132011:770c9b27:3` has no unsaved changes. Manager
status/instances responded; doctor retains its basename/path mismatch while
exact-path MCP queries succeed. No annotation, save or other mutation was made.

| Anchor | Address | Observed behavior |
| --- | --- | --- |
| `LoginInterface::RetireAgentClick` | `0x080eb300` | Takes up to 255 Name bytes before NUL, checks exact membership in a fresh listing and chooses confirmation or rejection. |
| `LoginInterface::RetireAgentMsgboxClick` | `0x080ec090` | Removes the box, rereads current Name, skips empty Name, otherwise attempts retirement and rebuilds rows regardless of result. |
| `App::RetireGame` | `0x0804d2f0` | Builds `.tmp`/`.usr` source/destination paths. Attempts optional companion copy then required profile copy; profile-copy success permits companion removal followed by profile removal. |
| `CopyFilePlain` | `0x08050390` | Opens source rb and destination wb even when the source open fails. Copies 256-byte chunks without checking read/write/close errors. |
| `RemoveFile` | `0x08050370` | Calls unlink and returns whether it succeeded; RetireGame ignores that result. |

No/title dismiss without storage work. Yes does not freeze the prompted Name or
repeat membership checking, so edits/reveals can change the name acted on. Native
file failure adds no dialog. These recovered UI rules remain for M7b2; storage
does not implement prompt membership, formatting or refresh.

The [source comparison](../source-revisions/2026-11-03-profile-retirement.json)
reviews Profiles/login and relevant tests. ScummVM adds checked raw stream copies
and required preservation of existing `.state0`/`.state1` before deleting a
profile. Standalone storage retains those protections without adopting their
codecs, compression, flat target namespace or backend cache. Session slots are a
source-derived extension, not part of the recovered native RetireGame.

## Owned operation

[ProfileRetirement](../../src/profiles/profile_retirement.h) captures absolute
active/retired selections and resolves their canonical roots on each attempt.
Both must already be directories; no HOME/retail lookup, implicit directory
creation or native save import occurs. A nested retired directory is supported.
The caller must keep storage quiescent during the synchronous operation.

The operation applies this integrity sequence:

1. Validate a nonempty flat name, roots and cross-role file aliases before writes.
2. Copy existing session slots in order 0, 1; any existence/copy error stops.
3. Attempt `.tmp`, then copy required `.usr`. A companion error does not gate it.
4. Only after required copies succeed, attempt active `.tmp` removal, then `.usr`.
5. Only after profile removal succeeds, attempt each existing session removal.
   Continue remaining slot removals after an error and retain the first failure.

Copies open the source before truncating a destination. They check the observed
size, every read/write and explicit stream close. The 64-KiB buffer bounds memory
without interpreting data, compression signatures or encodings. Zero-byte files
are valid. Ordinary existing retired files are overwritten, including truncating
longer previous contents. Missing/unreadable sources preserve earlier retired
copies. Required-copy failure leaves all active files; destinations already copied
or partially written can remain. There is no multi-file rollback, fsync/crash
durability guarantee or recovery journal.

`RetirementResult` contains stage, system error code and optional failed session
index. Companion copy/removal errors are separate and do not decide success.
Success requires profile removal and all required session removals. A failed
profile removal preserves its verified retired copy and active sessions. An
optional companion may be removed after its copy failed, following native behavior.
Results contain no names/paths, so later UI logs need not expose entered text.

## File identity and naming

Canonical roots must resolve to different directories. Before copying, regular
destinations must not alias any active bundle file, including another role.
Copy/removal refuse nonregular file entries rather than following symlinks,
traversing directories or opening special devices. Existing multiply-linked
destinations are not overwritten, protecting unrelated hardlink targets.
Explicitly selected root-directory links may resolve to directories; equivalent
root aliases still reject. These checks assume quiescent paths; standard path
operations do not provide handle-based protection against concurrent replacement.

Names reject NUL/control bytes, separators, Windows reserved punctuation and
device basenames, including extension/superscript forms. This portable write
boundary is stricter than Linux discovery and does not rename/drop scan entries.
POSIX filename bytes remain bytes; Windows paths use native wide filesystem/stream
overloads after UTF-8 conversion. No normalization or arbitrary name/size cap is
added; other filesystem constraints return errors. UI legacy conversion remains
pending.

The checked APIs follow the C++ draft's
[file identity](https://eel.is/c++draft/fs.op.equivalent) and
[non-following entry status](https://eel.is/c++draft/fs.op.symlink.status) contracts.
Portable reserved names/characters follow
[Microsoft's naming guidance](https://learn.microsoft.com/en-us/windows/win32/fileio/naming-a-file).
These define standalone validation, not recovered game policy.

## Pack boundary and checks

The fixed bundle layout, verified-copy deletion gate and alias/type checks belong
to C++ storage integrity. Packs will not receive paths, arbitrary file operations
or a way to unlink before required copies finish. M7b2 must put membership,
prompt/rejection selection, confirmation response, live-Name reread and refresh
policy in the selected base/custom behavior path, using existing catalog IDs.
No new behavior, Lua host API, pack/runtime version, string or saved schema is
introduced by this storage dependency. There is no second active UI rule.

[Checks](../../tests/profile_retirement.py) use a small C++ API adapter with real
temporary files. They cover multi-buffer/compression-like opaque bytes, empty
files, overwrite truncation, optional/required/session ordering, Unicode paths,
source/destination type errors, aliases, invalid names and no directory creation.
POSIX cases add symlinks, unreadable source, deletion denial and file-size limits
for buffered/bulk write failure; active bytes remain intact and partial retired
bytes are explicit. Permission tests skip privileged users; POSIX cases skip on
Windows. No fake general filesystem or production fault hook is introduced.

These checks do not force independent close-only or post-profile session-unlink
faults, concurrent mutation or storage crashes. Local preset/installed results
and platform limits are recorded in [historical slice log](../STATUS.md#historical-checks). They do not
prove native interactive parity, profile decoding/loading or the pending
default/custom retirement UI flow.
