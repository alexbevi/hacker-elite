# Two-slot session storage

M9b2 publishes and restores supported HESESS01 records in an explicit profile
directory. It checks fresh connected onboarding and content identity, selects the
highest valid generation and writes the other slot from a closed staging file.
It does not own live state, create sessions implicitly, advance time or run Lua.

## Native and source evidence

Read-only manager status/instances/doctor, PID 9614's Uplink.rep handles and exact
MCP metadata/options/functions identify `/Users/alex/Uplink.gpr`, program
`/Linux/uplink.bin.x86`, x86:LE:32:default, gcc, base 0x08048000, analyzed state
and 6710 functions. Imported SHA-256 is
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`;
the on-disk executable was hashed separately. Saved revision
`1792877132011:770c9b27:3` has no unsaved changes. Doctor retains the known
basename/path mismatch; exact queries work. No Ghidra mutation or native game
execution was performed.

Fresh App::SaveGame at 0x0804d880 writes the native Game save operation to a temporary
file, closes it, encrypts it and copies it to the user profile. Open/copy failures
return independently of success. App::LoadGame at 0x0804de90 opens the native world
stream and handles failure before its successful disconnect/reset and routing.
These confirm the native stream/lifecycle boundary, not two-slot generation rules.
See the earlier [record evidence](session-record.md) for the full load mapping.

The [five-path source comparison](../source-revisions/2026-11-03-session-storage.json)
records clean source HEAD 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. Source
session_save.cpp checks the connected agent, selects the greatest valid generation
from two slots, rejects equal generations and requires the caller's generation to
match before saving. It increments only after successful finalization. The model
and GameSession::open establish restore-before-create and save-before-live-publication.
These contracts are adapted; the Common SaveFileManager/serializer and native or
UPLKSESS import are excluded. The GPL notice remains in the new storage source.

## Store contract

[SessionStorage](../../src/game/session_storage.h) captures an absolute explicit
path. Each operation resolves its existing directory, rereads onboarding and
checks exact name/password, gateway/map and connected stage. Frozen gameplay/schema
compatibility is required; diagnostic releases do not affect it. Neither .usr nor
.tmp is changed. Missing or changed checkpoints prevent slot operations.

Slots are NAME.state0 and NAME.state1 with the profile's canonical spelling.
Nonregular/symbolic entries, multiple hard links and ASCII case aliases fail.
Files are read completely and closed before use; oversize recognized records read
only their header plus size/time metadata. The existing 4-MiB record limit applies.
No selected pack, resource path, locale or host time changes storage names.

Load returns no state only when both slots are absent. Otherwise:

- Choose the greatest valid nonzero generation. Equal generations conflict even
  when the bytes match. UINT32_MAX may be loaded but cannot be advanced.
- A recognized HESESS01 checksum failure, truncated recognized frame or oversized
  recognized record may recover from a valid peer. The result reports recovery.
  Read-only load never repairs, deletes or changes either slot.
- A foreign/unknown format, unsupported version/state, changed agent/gameplay,
  valid-checksum semantic/text failure, nonregular entry or I/O error is fatal.
  It cannot become a missing session or silently select an older compatible rule.
  Without a valid peer, recognized damage also fails rather than regenerating.

This is deliberately stricter than the source's general invalid-slot fallback.
A correctly framed record rejected by current catalogs/gameplay is not assumed to
be accidental corruption. This preserves the pack contract's explicit errors.
Partial/unknown magic is unsupported; the loader does not infer a native format.

Save checks the newest generation against the caller, rejects stale/overflowing
state and encodes a copy with generation + 1. It creates a uniquely owned staging
directory below the same root, writes, flushes and closes the record and applies file
permissions. It then rereads onboarding and both slots and compares presence,
size, modification time and retained bytes. A changed snapshot prevents publication.
Oversized damage has only a bounded header/size/time snapshot, not an unbounded hash.

Publication renames the closed file to the other slot, initially slot 0. The
selected record is never replaced. Only after success does the caller's generation
advance; its other fields stay untouched. Failure preserves the caller and the
selected slot. Cleanup removes only the newly owned staging directory. A cleanup
warning after publication does not undo success; old staging directories are not
reused or automatically removed. Retry retains the same prepared candidate/RNG;
it must not rerun initialization or deliver initial content again.

## Platform decisions and limits

Use standard filesystem operations rather than a Common compatibility layer or a
new dependency. The [C++ rename contract](https://eel.is/c++draft/fs.op.rename)
specifies POSIX-style replacement. Current
[Microsoft STL](https://github.com/microsoft/STL/blob/main/stl/src/filesystem.cpp)
implements it through MoveFileExW with replacement enabled; its permissions helper
maps to the Windows read-only attribute, not POSIX user isolation. Windows files
inherit the selected directory's ACL. This API does not create/manage Windows ACLs.
POSIX staging directories are 0700 and published files 0600.

Keep staging below the destination root so publication remains on one filesystem.
[MoveFileExW guidance](https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-movefileexw)
describes replacement/ACL requirements. The
[Microsoft replacement report](https://github.com/microsoft/STL/issues/5501)
also cautions against assuming atomic replacement in the presence of concurrent
readers. The store requires quiescent storage, as onboarding/retirement already do.
Rechecking is not a lock or atomic compare-and-swap against another writer.

The guarantee concerns preserving the selected slot, not preserving the inactive
slot through every OS replacement failure. There is no fsync/directory-sync or
power-loss durability claim. Filesystem/runtime failures report errors without a
fallback copy/truncate path. Process write failures, stale generations and normal
restart are checked locally; concurrent writers, power cuts, network filesystems,
Windows ACL enforcement and minimum platform versions remain unverified.

## Probe and checks

The installed session-storage probe has explicit --load, --create and --save-current
modes. Creation requires a prepared mask and explicit seed and refuses any existing
session or damaged-only state. Save-current requires an expected generation and
saves restored values without rerunning rules. Output includes selected slot,
recovery and cleanup status with credential values redacted. Inspection is prepared
before publication so a locale formatting error cannot masquerade as a failed save.

C++ checks cover mutable state across saves, stale callers, preserved selected
bytes, pending-draft retry, checkpoint preservation and no redelivery. POSIX tests
use a temporary RLIMIT_FSIZE with SIGXFSZ suppressed to force real partial writes
on both the first and a subsequent save, then restore the process limits and retry.
That fault injection is excluded on Windows. Python independently encodes damaged
and incompatible records, checks slot selection/recovery/conflicts/overflow, aliases,
symlinks, fresh completion, private file modes and pre-existing staging preservation.
Custom startup modules that throw still load and save without execution.

See [historical slice log](../STATUS.md#historical-checks) for exact checks and platforms. No rule, host,
text, base/runtime version, dependency pin or HESESS01/HEONBD01 wire change is added.
Next prepare a live session owner before gateway boot and profile restoration.
