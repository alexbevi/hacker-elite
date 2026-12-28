# File Copier

## Native reference

Read-only recovery uses /Users/alex/Uplink.gpr and exact /Linux/uplink.bin.x86,
x86:LE:32:default/gcc, base 0x08048000, 6,710 analyzed functions and saved revision
1792877132011:770c9b27:3, unsaved false. Imported/disk SHA-256 is
ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
Manager status/instances/doctor and exact MCP project/metadata/options identify
the reference. Doctor retains the known basename/path mismatch. No annotations
or original executable execution were performed.

| Qualified function | Address | Contract |
| --- | --- | --- |
| FileCopier constructor / GetState | 0x080c2210 / 0x080c07d0 | Null source, memory index -1, phase/counters/remote flag zero; GetState returns phase. |
| FileCopier::SetTarget | 0x080c1be0 | Phase 0 binds a real bank file and computes required work. Phase 2 rereads and clones the source before testing the destination. |
| FileCopier::Tick | 0x080c1350 | Visible-only phase transitions, CPU-unit work and remote disconnect/source checks. |
| FileCopier::CreateInterface / RemoveInterface | 0x080c0d30 / 0x080c0b10 | Create/remove four owned controls. Recreation does not reset game counters but initializes captions and width. |
| FileCopier::IsInterfaceVisible / ShowInterface | 0x080c0860 / 0x080c08f0 | Border registration determines visibility; Show raises controls. |
| FileCopier::BorderClick / CloseClick | 0x080c1670 / 0x080c16d0 | Select this PID / remove this task. |
| FileCopier::MoveTo | 0x080c1eb0 | Move all four controls with fixed offsets and raise them. |
| FileCopier::ProgressDraw / BorderDraw | 0x080c1710 / 0x080c18d0 | Width-dependent progress color and native normal/hover/pressed border palettes. |
| FileCopier_ReSetTargetProgram | 0x080c10b0 | Reselect only when this PID is the last completed target and no task is currently selected; remove returned animation IDs for its controls first. |
| TaskManager::SetTargetProgram / IsTargetProgramLast | 0x080dba10 / 0x080dba30 | Explicit selection clears the target-completed flag. Last-target eligibility also requires selected PID -1 and matching last PID. |
| TaskManager::SetProgramTarget / Update / RunSoftware | 0x080dbce0 / 0x080dbbf0 / 0x080dbd50 | Forward target, remember/deselect; schedule and move following tasks; construct/version/register/select the installed tool. File Copier's launch branch enables follow-mouse. |
| DataBank::GetData / Gateway::GetBandwidth | 0x08112640 / 0x08113700 | Resolve a memory slot through the sparse file array; use min(installed modem, definition bandwidth). |
| Data copy constructor | 0x08112060 | Clone the metadata object when placing/attaching. There is no retail file-payload buffer in this model. |

Fields at +0x1c/+0x20 are source bank/memory index; +0x24 is phase; +0x28 is
remote-origin byte; +0x2c/+0x30 are required/completed work. Source references are
not a downloaded snapshot. The native remote flag comes from fileserverscreen
in the target control ID, not a translated filename.

## Phases and order

- Phase 0, selecting source: a bank target of object type 0x16 binds only if
  GetData(memory index) returns a file. Free/other targets leave the source
  unchanged. Binding resets work but leaves phase 0 until the next visible Tick.
  SetTarget tail-calls MoveTo(target button x, y, 1000); the decompiler misses its
  arguments, which are confirmed at 0x080c1d67..0x080c1d8e.
- The first visible Tick with a bound source changes 0 to 1 and requests immediate
  Downloading... text. It consumes no supplied work units and does not yet test
  connection/data availability. A phase-0 task without a source only tries the
  conditional C++ reselection helper.
- Phase 1, downloading: check remote IsConnected, then source GetData, before
  checking units. Either missing condition removes the task. Nonpositive units
  return. Positive units increment the completed counter, update width and stop
  at the first completed >= required. Phase becomes 2 and Select memory slot
  is revealed through the default caption duration. Excess units are discarded.
- Phase 2, awaiting destination: Tick checks only the remote connection. It does
  not reread the source file until SetTarget. The last-target helper may reselect
  the tool. A remote copy observes any live connection; native code does not
  require the original target address or authentication grant to remain current.
- A phase-2 target first resolves the original source slot. If absent, remove
  the task even when the destination type is wrong. Otherwise clone Data. A bank
  target uses requested placement, or first-fit when index is -1; native placement
  result 0 publishes the clone and sets phase 3. Message type 0x03 attaches the
  clone and sets phase 3. Other/occupied targets retain phase 2. Native rejected
  paths leak that temporary clone; C++ must use RAII instead.
- Phase 3, stored: the next visible Tick clears source/index, counters and remote
  flag, resets width to 120, reveals Select source and tries conditional reselection.
  Hidden Tick returns before every phase, including disconnect detection/reset.

There is no encryption/compression/version multiplier in the recovered work
path. Copying preserves metadata. Close removes the task; shared TaskManager
save/load drops transient tasks rather than serializing source pointers/counters.
No copier-specific sound request occurs in these methods.

### Message target reachability

Read-only Ghidra inspection of Linux x86 revision `1792877132011:0c9fe5fc:47`
confirmed that `FileCopier::SetTarget` (`0x080c1be0`) handles object type 3.
It clones the source, calls `Message::AttachData` (`0x08162ec0`) and sets
phase 3. `AttachData` replaces the previous attachment with an owned copy.

The stock composer does not expose that task target. `SendMailInterface::Create`
(`0x0807da30`) binds File to `FileClick` (`0x0807e960`), which toggles the
file list. `AttachFileClick` (`0x0807e990`) selects from gateway Memory and
calls `Message::AttachData` directly. The callable references to
`TaskManager::SetProgramTarget` (`0x080dbce0`) are the cypher, UserID,
File Server, LAN, Logs, Memory, password and Connection Analysis controls.
None supplies the composer's Message object. This establishes an internal
attachment branch and a separate player-operated picker in the inspected build.

## Numeric stores

SetTarget at 0x080c1cec first FILDs size and FSTPs it to binary32. Bandwidth is
loaded as an exact signed integer. FDIVR computes stored-size / bandwidth in the
live x87 stack. FST at 0x080c1d26 stores a binary32 copy without popping it; FMUL
uses the retained binary80 ratio and the binary32 constant 45 at 0x081a2774.
FLDCW/FISTP at 0x080c1d2f..0x080c1d35 truncates toward zero into required work.
Do not round the live ratio through that non-popping store.

Tick increments at 0x080c151f. Width calculation at 0x080c14d0..0x080c14fd loads
both counters as integers, divides in binary80, multiplies by binary32 120 from
0x081a2084 and truncates to signed 32 bits. A required count of zero still executes
one positive work unit and its completion comparison. Its width calculation
then divides by zero. Counter behavior is implemented; exact nonfinite conversion,
FP exception mode and zero-work raster behavior must be resolved in T9b2's C++
presentation work. No invented minimum duration is imposed on the default rule.

The integer-loop result for supported counters is capped at max(required, 1).
A constant-time Lua update produces the same final counters/phase; native dirty
requests inside the loop do not draw intermediate frames. Public checks compare
288 input combinations with an independent rational binary32/binary80 model,
plus zero/partial/huge work and one-phase-per-Tick boundaries.

## Presentation mapping for T9b2

The icon is 265,432,20x15, using software/cpy.tif and tooltip File Copier. Border
is 285,432,120x15. Progress is 285,433,120x13, initially Select source, with tooltip
Shows the fraction of the download already completed. Close is 405,433,13x13,
using close/close_h/close_c.tif and Close the FileCopier (and stop downloading).
MoveTo uses icon origin, border/progress x+20, progress/close y+1, close x+140.
Progress text begins x+5, baseline y+3+h/2, small font 5, without a control scissor.
Its color derives from binary32 width/100, doubled on hover, with green=1.5-value,
blue=value and alpha 0.6. Border alpha is 0.85; pressed takes precedence over hover.

CreateInterface recreates width 120 and Select source even during a live transfer.
Phase-1 Tick updates width without replaying the phase-0 Downloading caption;
phase-2 Tick does not restore its ready caption. The window retains its own
presentation state through these transitions.

## Selected rule implemented in T9b1

[FileCopierRule](../../src/game/file_copier.h) activates
org.hackerelite.base:tasks.file-copier through ContentSet::activate, requiring
file-copier-v1 under base 0.111.0/runtime v111. evaluate(event, phase, required,
completed) consumes bounded read-only source/target/work facts and publishes one
candidate state plus none/bind-source/store/attach/clear-source/retire. Default
Lua owns work calculation, phase decisions and outcomes. C++ validates facts,
source-binding/state extents, effect capabilities, budgets, types and lifetime.
Only target evaluation has scratch extended-math/binary32-store hosts. No rule
can read filenames, control IDs, clocks, RNG, UI controls or arbitrary world files.

[The API](../content/file-tools.md#file-copier-rule) defines the engine-created extension
point; Ghidra supplies its default behavior, not the meaning of the modding API.
The fast-copy example halves work and uses a minimum of one, deliberately changing
the default zero-count case. Candidate requests do not publish files or attach
mail. Actual task/source references, C++ view and destination publication remain
T9b2/T9c/T10. This slice adds no launch capability, UI catalog or save field;
state_schema is null and transient rule counters are not serialized Lua locals.
It does not establish L3 recurring-gameplay/save/restart acceptance.

<a id="t9b2a-last-target-ownership"></a>

## Last-target ownership

Fresh read-only recovery of the same project/program/hash/revision confirms
TaskManager::SetTargetProgram at 0x080dba10, IsTargetProgramLast at 0x080dba30,
SetProgramTarget at 0x080dbce0 and FileCopier_ReSetTargetProgram at 0x080c10b0.
The manager retains the known doctor basename/path mismatch; exact-path MCP
reads and the on-disk/imported SHA-256 agree. No annotation or native execution
was performed.

SetTargetProgram with a real PID clears the completed flag at +8, copies the old
selected PID at +4 into last at +0xc and publishes the new selection. PID -1
preserves the flag but still overwrites last with the old selection. Thus an
explicit drop while already deselected cancels eligibility. SetProgramTarget
with a non-null object and selected PID invokes the target handler, sets the
completed flag, records the selected PID as last and clears current selection.
IsTargetProgramLast requires the flag, selected PID -1 and a matching last PID.
File Copier's helper checks that predicate before cancelling returned animations
for its four controls and selecting itself. It cannot take selection from another
tool.

[TaskRegistry](../../src/game/task_registry.h) now owns the equivalent transient
state through completeTarget and isLastTarget. Complete requires the currently
selected live handle and active registry. Invalid, foreign, stale or inactive
requests fail without changing selection. Selection/admission clears eligibility;
manual deselection follows the native old-selected-to-last order. Typed handle
validation also prevents retired/replaced tasks from acquiring selection. Removal
and cancellation explicitly invalidate their retained ownership. CPU priority
changes and work dispatch do not change it.

SessionFileTarget records successful ignored bank targets this way. Surviving
Password Breaker targets record completion before durable RNG/security/code
publication; a failed operation follows existing retirement/cleanup. Neither task
starts automatically reselecting. File Copier's actual reselection, animation
cancellation and task/window remain T9b2b. Native EclIsNoCaptionChangeActive at
0x08177cd0 returns the first matching animation whose +0x38 field is zero; the
remaining animation/layout work must not assume this means captions.

Synthetic default/custom CPU-provider checks cover completed versus manual drop,
intervening and same-task selection, invalid/foreign/stale handles, admission,
unrelated removal, self-removal during Tick and cancellation. Existing real
file-server and Password Breaker contracts assert their completed-origin handles.
There is no new Lua API, game rule, saved state or catalog. Full File Copier,
physical-window, native runtime/raster and platform acceptance remain open.

<a id="t9b2b-runnable-task-and-c-window"></a>

## Runnable task and C++ window

Read-only exact-path calls reverified the reference identity above, including
the imported hash, language/compiler, image base, 6,710 functions and saved
revision. FileCopier::Tick/CreateInterface/ProgressDraw/BorderDraw were reread,
with animation registration and dispatch below. No native annotations or retail
executable execution were performed. The standalone starting commit is da31c6a.

### Animation and numeric details

EclRegisterMovement at 0x08178870 requests type-1 linear movement.
EclRegisterAnimation at 0x08178450 stores binary32 displacement rates and a
separate caption pointer at +0x38. A movement passes a null caption. Default
EclRegisterCaptionChange at 0x08178780 uses strlen(text)*50 ms; an explicit zero
duration becomes 1 ms. EclUpdateAllAnimations at 0x08178a20 only changes position
or size when the corresponding rates are nonzero. A caption therefore does not
freeze another movement or overwrite a directly assigned progress width.
The last-target helper cancels matching non-caption animations before pickup.

The C++ view owns one current movement, separately from caption reveal. It
uses the native offsets, 1,000 ms source movement, binary32 rates, truncated
displacements and endpoint snap. Pickup/follow cancels movement while retaining
caption reveal. This replaces native animation-slot ownership rather than
replicating its raw DArray slot coexistence/reuse. No general ECL compatibility
layer or Lua animation API is introduced.

Disassembly at 0x080c14d0..0x080c14fd divides integer counters in binary80 and
multiplies by 120 before FLDCW selects truncation for FISTP. The division and
multiplication retain round-to-nearest arithmetic; truncation applies only to
the final signed conversion. Thus 1/3*120 yields width 40, while 21/40*120 yields
62 after the binary80 division. Exact rational flooring alone would yield 63
for the latter and is not the native operation sequence.

With required zero, the first work unit leaves completed=1. Under masked x87
exceptions, division by zero followed by signed FISTP produces integer-indefinite
0x80000000. This follows Intel's documented [FIST/FISTP masked response](https://www.intel.com/content/dam/www/public/us/en/documents/manuals/itanium-architecture-vol-4-manual.pdf)
and [IA-32 integer-indefinite encoding](https://www.intel.com/content/dam/support/us/en/documents/processors/pentium4/sb/25366521.pdf).
An authored Intel macOS x87 instruction probe using arithmetic CW 0x037f and
conversion CW 0x0c7f confirms widths -2147483648, 40, 120 and 62 for 1/0, 1/3,
270/270 and 21/40. The running Linux game's exception mask/control word remains
unmeasured. The portable view explicitly models this masked result; it does not
claim parity with a hypothetical unmasked trap.

Native ProgressDraw emits reversed GL vertices for a negative width. The SDL
view retains the signed control width, normalizes the quad in 64-bit arithmetic
and clips it to the viewport before drawing. A zero-work readback checks the
leftward green region without relying on overflowing SDL geometry. The
[file-tool view](../content/file-tools.md#file-tool-window-bindings) supplies the
color table using width divided by 100, doubled on hover, with red zero, green
1.5 minus that value, blue equal to it, and alpha 0.6. Reinspection of ProgressDraw
at revision `1792877132011:0c9fe5fc:47` confirmed the formula in File Copier and
Log Deleter. The border
uses alpha 0.85 and the recovered opposed-corner palettes: normal
(.2,.2,.4)/(.3,.3,.5), hover (.2,.2,.5)/(.5,.5,.6), pressed
(.5,.5,.6)/(.7,.7,.6). Only hover/pressed draw the .3,.3,.7 outline. Read-only
reinspection at revision `1792877132011:0c9fe5fc:47` confirmed the same choices
in FileCopier::BorderDraw and LogDeleter::BorderDraw. The
[shared file-tool palette](../content/file-tools.md#file-tool-window-bindings)
declares these colors. Texture alpha uses an 8-bit approximation. Native OpenGL
raster parity remains unmeasured.

### Ownership and supported route

[FileCopierTask](../../src/game/file_copier_task.cpp) is a session-owned Task
through the shared registry. It copies the gateway definitions at installed
admission; source targets use the current definition name and modem. Default and
custom providers activate through the same FileCopierRule API. C++ retains the
remote bank's host identity and memory slot, not the initial FileId or a cloned
Data object. Initial clicks still validate FileId, bank/grant/session scope and
the selected task after the Lua firewall query. Later work resolves the slot
again, including a replacement file, while retaining the initial work count.
Connection/grant changes do not invent a requirement to remain on the source
host. Default hidden work returns before source/disconnect checks.

Target candidates use a fresh selected VM and are accepted only after checked
commit. Deferred commands retain the task across self-removal and discard stale
preparation. Provider/preflight failure retires without fallback or partial
progress. Session-reset-during-preparation checks cover both returning and
throwing callbacks. Prepared render services/session outlive the command.

The [Lua task view](../content/file-tools.md#file-copier-window) declares
the four control rectangles, artwork and release actions. It selects
caption recipes and progress actions from task observations. The native
adapter owns control lifetimes, caption reveal, movement interpolation
and progress width conversion.
The default window opens with Select source and width 120 even when the task
already has work in progress. Seven file-copier.ui catalog keys have
[native use-site provenance](content-origins.json).
Reference English is unclipped. Localized captions use whole graphemes and a
115-pixel horizontal clip after the native x+5 text inset, with full vertical
glyph ink. A transition retains the old caption's rendering until new text
appears, including translated source text followed by reference English.

Software / File Utilities now launches the installed copier; an authorized
remote file row binds its actual source and starts selected Lua work. Source,
download, ready, reset and retire presentation are connected. Store/attach
candidates report unavailable without consuming the ready task or publishing a
file. Gateway-memory source selection, destination publication, attachments and
access logs remain T9c/T10 or separately queued work. Base/runtime v111, thirteen
providers, Lua hosts and body 6 are unchanged. Transient copying is not L3's
recurring-world-rule/save/restart proof.

<a id="t9c1-bank-placement-2026-11-12"></a>

## Bank placement

Exact-path inspection reverified the reference program, imported SHA-256 and
image base above. Fresh MemoryInterface::MemoryBlockClick 0x0807af10 forwards
baseoffset + the clicked row to TaskManager::SetProgramTarget. It does not round
to the first block of a file or require a remote grant. FileCopier::SetTarget
0x080c1be0 rereads its retained source in phase 2 and copies all seven Data fields
before destination dispatch. A missing source retires the task. Bank index -1
uses FindValidPlacement 0x08111b80; IsValidPlacement 0x08111ac0 must return zero
before PutData 0x081124a0 and phase 3. Rejection retains phase 2. The
[bank ledger](file-banks.md#bank-identity-placement-and-deletion) supplies sparse
insertion, status order, zero-size and persistence contracts. No native binary
execution or annotations were performed.

The standalone source reference now distinguishes gateway memory from a remote
host bank. Both resolve the current memory slot, so a replacement accepted
before targeting supplies the new metadata. The existing selected Lua rule
receives local/remote facts and decides store/reset outcomes. C++ prepares a
copied destination bank with a new bank-scoped FileId and validates the resulting
session. It does not duplicate a downloaded snapshot or copy a translated name.
Native rejected-clone leaks are replaced with RAII; malformed/integrity failures
cannot leave a partial file-array insertion.

SessionFileTarget captures bank/registry/session scope. Remote targets retain
route, principal, access/security epochs and firewall-before-row ordering.
Gateway targets validate the displayed FileId at any individual block; -1 is an
explicit first-fit request in the C++ API. They do not borrow a remote grant.
Targeting a ready remote copy does not invent an IsConnected check absent from
native SetTarget; visible Tick still owns the disconnection branch. Preparation
and commit are separate, and changed source/destination/task/view scopes reject
without publishing a bank or consuming a different task.

The read-only bankAfter preview lives only until command commit/destruction.
Memory prepares/renders candidate labels before commit, then publishes its page
without allocation. File Server prepares candidate rows and newly required
scrollbar assets; its next update rebuilds controls from the committed bank.
Failed presentation preserves the ready copy and world. The existing standalone
whole-UI out-of-memory boundary is unchanged; exhaustive allocation-failure
rollback is not claimed.

Successful store records target completion and enters phase 3. The next visible
eligible Tick clears source/counters, restores the source prompt and conditionally
reselects the copier. Paused placement can retain phase 3. A selected following
tool must be dropped with right release before clicking its Close control.
Copied metadata persists in existing body-6 banks; ordinary restore drops running
tasks. Default and fast-copy providers use the same API and checked publication.
There are no new Lua hosts, catalogs or saved fields; base/runtime v111 stays
current. Mail targets remain T10, and chapter-two committed-file observation
must still be implemented/verified in T11. This does not close L3 or either plan.
