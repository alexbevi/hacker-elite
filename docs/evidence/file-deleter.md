# File deletion and single-file mission prerequisites

## Reference and scope

Read-only MS8a1 recovery at standalone baseline `40400e3`. Manager status,
instances and doctor identify Ghidra 12.2/MCP 7.0.0, PID 9614 and project
`/Users/alex/Uplink.gpr`. Doctor retains its basename/qualified-path mismatch;
exact-path MCP reads confirm `/Linux/uplink.bin.x86`, x86:LE:32:default/gcc,
base 0x08048000, 6,710 functions, analyzed true, imported SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Function reads report `1792877132011:770c9b27:4`, unsaved false. No annotations,
binary changes or native execution were performed.

This slice implements selected deletion-work policy only. The recovered task,
UI, type-2 mission evaluator and generator below define later prerequisites;
they are not enabled by adding the work rule.

## Task contract

| Qualified function | Address | Observed contract |
| --- | --- | --- |
| FileDeleter::FileDeleter | 0x080c3b50 | Null source, memory index -1, phase 0, required/completed work zero, remote flag true. |
| FileDeleter::SetTarget | 0x080c36c0 | Only phase 0 accepts a DataBank object with a live file at the supplied memory slot. Retains bank/slot, resets completed, sets required to size*9. The control ID's fileserverscreen substring sets the remote flag. |
| FileDeleter::Tick | 0x080c2e20 | No work or source checks without a visible interface. Phase 0 with a bound source changes to phase 1 and Deleting..., without consuming the supplied allocation. Phase 1 checks remote connection, then a live source, then positive allocation. Each unit increments completed; at required it enters phase 2, shows Finished and removes the source. It discards surplus allocation. |
| FileDeleter::Tick, phase 2 | 0x080c2e20 | A later visible tick clears source/slot/work, restores phase 0 and remote=true, resets progress width to 120 and reveals Select target. This reset does not consume work or recheck the deleted source. |
| FileDeleter::IsInterfaceVisible | 0x080c2330 | Tests for filedeleter_border PID. The table at 0x081a28e8, slot +0x1c, points here, resolving Tick's virtual visibility check. |
| FileDeleter::CreateInterface | 0x080c2800 | Title at 265,450,20,15 using software/del.tif. Border at 285,450,120,15; progress at 285,450,120,13; close at 405,450,13,13. Uses Select target and native title/progress/close tooltips. |
| FileDeleter::MoveTo | 0x080c37f0 | Moves title at x,y, border x+20,y, progress x+20,y+1, close x+140,y+1, then raises all controls. |
| FileDeleter::BorderClick / CloseClick | 0x080c3150 / 0x080c31b0 | Select this PID / remove this task and stop work. |
| FileDeleter_ReSetTargetProgram | 0x080c2b80 | Reselects only the eligible last-target PID, cancelling its control animations first. Tick calls it after completion and reset. |
| TaskManager::SetProgramTarget | 0x080dbce0 | Forwards object/control/slot to the selected task, then remembers and deselects it, even if that task ignores the target. |
| TaskManager::RunSoftware | 0x080dbd50 | Constructs FileDeleter for the installed File_Deleter identity, then uses the shared version/register/select path. |
| FileServerScreenInterface::FileClick | 0x0809af70 | Running firewall rejects before row targeting. Real rows forward their bank/memory start; Memory uses its existing individual-slot path. Native access logging remains a separate mechanism. |
| DataBank::RemoveData / RemoveDataFile | 0x08112a00 / 0x08112940 | Resolves the selected memory slot, removes its one sparse Data entry and all memory references to that entry. Other entries and capacity remain. Marks formatted when no live files remain. |

SetTarget's LEA at 0x080c3731 computes size+8*size with no floating-point or
version/modem term. Its tail call is incompletely rendered by the decompiler.
Assembly 0x080c3763..0x080c378e passes MoveTo(button.x, button.y+button.height+1,
1000), verified against vtable slot +0x24 pointing to 0x080c37f0. Task phases,
visibility, motion, captions, selection/reselection and source lifetime belong
to C++. Selected Lua chooses work cost and progress/delete outcomes.

Native phase-1 work checks failure conditions even with zero allocation. A
zero-size file still needs the first positive unit, because the counter increments
before comparison. Lost remote connection or missing source removes the task
without deletion. Native retains a raw bank/slot, which can resolve a later
replacement; standalone task integration must capture FileId/session/bank identity and reject stale
publication. That typed lifetime guard is a deliberate integrity adaptation.

## Mission contract for later slices

Person::Update 0x08163a20 handles one queued message for a non-PLAYER recipient.
For a PLAYER sender, it scans matching mission contact and a body substring of
the mission description before IsMissionComplete 0x081325e0 dispatches type 2 to
IsMissionComplete_DestroyFile 0x08131a40. No attachment is required. A real target
VLocation/computer is a prerequisite; a missing location is a native assertion,
not evidence of successful deletion.

For a named file, DataBank::GetData(char*) 0x08112f40 scans valid Data entries
and compares exact titles with strcmp. Absence completes; presence replies
According to our sources, the file has not yet been deleted. It does not inspect
the player's files, attachments, backup locations, encryption or compression.
The ALL marker at 0x081b7f24 instead requires matching Uplink news type 3 or 6.
Without it, the response is We have not heard word yet that the damage has been
done. ALL and news therefore require separate mechanisms.

MissionCompleted 0x0812f480 uses the existing full/half/already-paid balance and
reply policy, Uplink difficulty score, Neuromancer change by mission type, linked
host hiding and success cue. The table load at 0x0812f61c reads 0x0818fbc0;
the first three signed int32 entries are 0,0,5. Type 2 therefore adds five
Neuromancer score. ConsequenceGenerator::MissionCompleted_DestroyFile 0x081225f0
returns immediately for named files. Only ALL can generate the retaliation
trace job. Person::Update removes the completed assignment and continues its
native incrementing-index scan. Existing mail ordering/publication remains the
starting point, with a new selected objective predicate and type-2 reward policy.

Generate_DestroyFile 0x0813dad0 draws the single/ALL branch, selects low-security
type 2 for a single file, and returns no mission on an employer/target-owner match.
Generate_DestroySingleFile 0x0813c520 creates unencrypted type-1 Data and a type-2
mission, uses real bank placement/growth/
randomization, and preserves distinct minimum/automatic-accept ranks and Contact
ceiling. Its payment mean is difficulty*800, unlike theft. Its details request
destruction of data/backups and a notice to the employer, without an attachment.
Full numeric store/conversion vectors, new catalogs, supported type validation,
Contact fact mapping and initial/live generation remain to be implemented and
checked before enabling offers. Starter B at 0x0815a450 is also separate from
the ordinary mixed-family attempts.

## Selected work rule

MS8a1 adds org.hackerelite.base:tasks.file-deleter through ContentSet::activate,
with FileDeleterRule as its C++ owner. The
[public contract](../CONTENT_PACKS.md#file-deleter-work-rule) defines required(size)
and advance(required,completed,units), with only a scoped publish(completed,erase)
candidate host during advance. There are no file, phase, UI, clock, RNG or storage
hosts. Fresh VMs prevent hidden locals from changing the next query. C++ bounds
inputs/results, requires one publication and retires failed/cancelled owners
without fallback. It does not reproduce the nine-unit factor or completion test.

The default rule chooses size*9. Zero allocation preserves progress without a
delete outcome. Positive allocation advances to at most max(1,required), emitting
erase at the threshold, retaining the native zero-size first-unit behavior.
Custom providers can change both calculations, suppress deletion at the threshold
or emit an earlier delete candidate. C++ must still validate the actual captured
file and atomically publish its removal in the later task slice.

Base 0.139.0/runtime v136 add file-deleter-v1, the twenty-fourth game behavior and
two exports, for 52 total. All schemas remain null. Numeric patches, catalogs,
record body 13 and known saved world facts are unchanged. Runtime fingerprints
remain diagnostic; the active selection owns future work. No task/VM progress is
serialized and File_Deleter remains unlaunchable until integration.

Local macOS checks pass:

```sh
cmake --build --preset dev --target file-deleter-contract hacker-elite
ctest --preset dev -R '^file-deleter-contract$' --output-on-failure
```

Because the exposed feature/runtime identity also changes, the shared loader/
snapshot check passes after building gameplay-pack-contract and
hacker-elite-pack-probe and running
`ctest --preset dev -R '^gameplay-pack-contract$' --output-on-failure`.

The rule check covers native costs at zero/normal/maximum bank size, zero work,
the exact completion boundary, surplus/INT32_MAX allocation, zero-size first work,
custom cost/speed/early/suppressed outcomes, repeated fresh exports, caller input
rejection without poisoning the rule, cancellation and malformed/late/budget/
heap/module-scope failures without fallback. Exact dependency updates in 85
existing fixtures change no other test logic. The app build checks staging of
the new script/manifest and runtime identity. No task, deletion, UI, save/reload,
native execution, other-OS or hosted-CI parity is established by this rule check.
