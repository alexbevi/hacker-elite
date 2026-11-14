# Read-only profile discovery

M7a1 supplies a standalone directory service and installed profile probe. It
establishes the storage/filename boundary before roster UI and selected Lua
policy. Listing a name does not establish that a save can be loaded.

## Native and source evidence

Read-only Ghidra verified `/Users/alex/Uplink.gpr`, program
`/Linux/uplink.bin.x86`, `x86:LE:32:default`, gcc, base `0x08048000`, 6,710
analyzed functions and imported SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Saved revision `1792877132011:770c9b27:3` had no unsaved changes. Manager
status/instances responded; doctor retains the basename/path mismatch. Exact-path
MCP identity/decompilation queries succeeded. No Ghidra mutation was made.

`App::ListExistingGames` at `0x0804d160` opens the active directory, iterates
readdir entries and applies `strstr(name, ".usr")`. The first lowercase marker
terminates the copied displayed name. It performs no content read, extension-end
check, sorting, deduplication or file-type check. Backup suffixes, empty names,
directories and symlink names can therefore enter the roster. Open failure
returns an empty array. The native 255-byte assertion is not reproduced.

`App::Set` at `0x0804e4d0` chooses `$HOME/.uplink/` as the Linux active directory,
with `userstmp/` and `usersold/` below it. Without HOME, it chooses users,
userstmp and usersold beside the executable. Those observations establish roles;
they do not select a standalone default or authorize original-data migration.

`LoginInterface::CreateExistingGames` at `0x080eb560` registers sequential
`username N` controls in listing order. `UserNameClick` at `0x080ea9a0` starts
Name and PASSWORD caption changes without a focus update. Those UI/policy
contracts are recorded as the next dependency; no immediate field assignment or
second selection rule is introduced here.

[Source review](../source-revisions/2026-11-03-profile-discovery.json) compares
Profiles and login inputs with the initial inventory. ScummVM adapts discovery to
a case-insensitive flat `<target>.user.*.usr*` save namespace. That prefix exists
for SaveFileManager and is not adopted as the standalone native-directory format.
Its onboarding/session codecs, copy/remove operations and UI code remain excluded.

## Standalone ownership and bytes

[ProfileDirectory](../../src/profiles/profile_directory.h) owns an explicitly
selected active path and returns owned filename/name values. Each call scans
again, nonrecursively, in the current host iterator order. It never opens profile
contents, creates directories, consults HOME, selects an asset path or writes a
file. Relative paths resolve against the working directory at scan time; callers
that need a stable location across working-directory changes must pass an
absolute path. No native/ScummVM data is imported automatically.

The first lowercase `.usr` marker and duplicate/empty names are preserved.
No file-type filter is added, including for broken symlinks. A missing/unreadable
root or iteration/conversion failure returns an error and no partial roster.
This adds explicit diagnostics to native empty-on-open-failure behavior.
The OS error category/value is diagnostic, not a portable saved error code.
Directory mutation is not a transactional snapshot; no stronger concurrent-scan
or filesystem-order guarantee is claimed.

POSIX names remain filesystem bytes. Windows paths use wide arguments and
convert filenames to UTF-8. Name extraction does not guess an encoding, normalize,
case-fold or sanitize bytes. Keep the owned filename as storage identity; do not
reconstruct a path from the displayed name, which can be empty or duplicated.
UI integration must define an explicit text boundary before rendering legacy
names. Discovery alone grants no write/load capability.

The installed `hacker-elite-profile-probe ACTIVE_DIRECTORY` emits JSON:

- `entries` preserves discovery order. Each entry has `name` and `filename` when
  their bytes are valid UTF-8, or null otherwise. `name_hex` and `filename_hex`
  always preserve the complete corresponding bytes, including invalid UTF-8.
- `error` is null on success or an OS category/value/message object on failure.
  An unencodable diagnostic message is null. Failed scans have no entries.
- Exit status is 0 for a successful scan, 1 for failure and 2 for wrong arguments.
  Empty success and failed scanning are distinct. File contents remain opaque.

[The output adapter](../../tools/profile_output.h) uses the existing strict JSON
encoder to validate display strings and preserves bytes separately. It introduces
no replacement-character decoding. Probe output is explicitly requested data;
there are no automatic filename/name logs. The service has no JSON, SDL, ICU,
asset or script dependency. Only the probe/test adapter links existing JSON.

## Pack boundary and next work

Filename interpretation and directory I/O belong to C++. The next roster slice
will expose a bounded owned snapshot and checked field/caption operations to a
selected base-pack rule. Default/custom selection policy must use that same
public host API; it must not give Lua arbitrary paths or filesystem functions.
User names are profile data, not catalog entries. Tooltip/error text must use
catalogs. Preserve native caption timing and prefix observation when connecting
selection to Proceed. No behavior, host feature, pack version, runtime tag,
catalog entry or saved schema changes in M7a1.

## Verification limits

[Directory checks](../../tests/profile_directory.cpp) cover fresh scans, owned
results, removal, missing-root failure/recovery and direct byte-preserving JSON
serialization. [Probe checks](../../tests/profile_directory.py) cover marker/case
rules, order, duplicate/empty/Unicode names, opaque contents, no recursion,
directories, broken links and mode-unreadable files. Synthetic hashes/mtime stay
unchanged. POSIX filesystem byte cases and permission/link setup are conditional
on host capabilities. APFS here rejects invalid UTF-8 filenames at creation, so
that filesystem case is skipped; the invalid-byte JSON contract is tested directly.

Executed presets/install checks are in [historical slice log](../STATUS.md#historical-checks). No retail
save was used or changed. No mid-iteration failure was deterministically injected,
and concurrent mutation, Windows/Linux execution, native-profile decoding,
retirement, roster rendering, selection animation and supported resume remain
outside this slice.
