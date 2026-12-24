# Tutorial task lifecycle and CPU dispatch

## Identity and scope, 2026-11-09

Fresh read-only inspection uses the same hash-verified retail Linux program as
[T1a](tutorial.md): Uplink.gpr, /Linux/uplink.bin.x86,
x86:LE:32:default/gcc, base 0x08048000, SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Responses retain saved revision `1792877132011:770c9b27:3`, unsaved false.
The standalone checkpoint before this recovery is `96c7fd3`.

This specifies common task mechanisms needed by Tutorial. It does not recover
all password, trace, copy, catalogue or mission implementations. No native or
standalone gameplay was executed in this documentation slice.

## Entry, identity and ownership

| Native function | Address | Contract |
| --- | --- | --- |
| SWInterface::SoftwareClick | 0x080812f0 | Parses canonical title/displayed float version, searches live installed Data for exact title and finite equal version, then RunSoftware, runsoftware.wav and menu close. A missing match only closes the menu. |
| ScriptLibrary::Script43 | 0x0805f430 | Requests Tutorial 1.0 directly; this script path has no separate installed-file check. |
| TaskManager::RunSoftware | 0x080dbd50 | Name selects a constructor, then SetVersion, register and SetTargetProgram. Unknown names warn and return. No deduplication or installed-file check exists inside this function. |
| SvbRegisterTask | 0x0817bd00 | Allocates wrapper, assigns increasing PID/name/task, sets zero priority, appends, redistributes priorities, updates columns, calls Initialise, and creates the task interface if the CPU interface is visible. |
| SvbGenerateUniquePID | 0x0817ab70 | Increments the process task counter and returns the incremented EAX value. Reset returns the counter to zero. |
| TaskWrapper constructor | 0x0817c130 | Zero priority and accumulated work; task/name pointers initially null. |
| SvbGetTask(name) / SvbGetTask(PID) | 0x0817bbe0 / 0x0817aef0 | First list-order matching canonical name, or matching PID. Duplicate names are possible and not interchangeable with instance identity. |
| Tutorial::Initialise / UplinkTask constructor | 0x080ddcc0 / 0x080e53e0 | Initialise is empty. Base task starts with no target, version 1.0 and follow-mouse false. |
| SvbRemoveTask(PID) | 0x0817b860 | Removes interface before destruction, captures the removed priority, removes/frees wrapper, redistributes remaining priorities and updates columns. |
| SvbReset | 0x0817bdd0 | Removes tasks, empties the global list, zeroes next PID and reinitializes CPU interface state. Its list mutation during index traversal is not a safe ownership model to copy. |

The Tutorial vtable at 0x081a8328 resolves slots +0x08 Initialise, +0x0c Tick,
+0x10 CreateInterface, +0x14 RemoveInterface, +0x18 ShowInterface,
+0x1c IsInterfaceVisible, +0x20 SetTarget and +0x24 MoveTo. TaskManager's vtable
at 0x081a48e8 resolves +0x08 Load, +0x0c Save and +0x14 Update. These memory
reads disambiguate indirect calls rather than guessing their order from names.

The default must support distinct task instances and first-match name queries.
Use stable generated handles in the standalone API; indices are presentation
positions and old handles cannot address reused tasks. Retain live owners while
callbacks run. Stage registry changes and avoid accessing a deleted wrapper after
Tick. SvbCycle uses a live index/list length and touches the wrapper after its
callback; reproducing dangling pointers or reset traversal leaks is unnecessary.
Document any supported callback mutation ordering when that API is implemented.
Tutorial Tick itself does not remove or spawn tasks.

## Time and update order

Game::Update 0x0805ab80 gates World, View and Interface updates on game speed > 0.
Interface::Update 0x08062ef0 orders local, remote, then TaskManager. Thus world
changes and current UI observations precede tutorial task evaluation. Pause stops
these task evaluations; positive speeds do not multiply the CPU work budget.
Unpaused Ecl animations/audio and autosave have their own existing owners.

TaskManager::Update 0x080dbbf0:

1. Read EclGetAccurateTime, which uses gettimeofday in milliseconds at 0x08177bb0.
2. If trunc(now - last_cycle) > 99, sum installed CPU hardware speeds through
   Gateway::GetCPUSpeed 0x08113ee0 and dispatch one SvbCycle(sum / 10), using signed
   integer division toward zero. CPU speed is reread each dispatch.
3. Read time again and store trunc(now) as last_cycle. There is no loop or elapsed
   multiplier to catch up missed 100-ms periods. Empty task lists still advance
   this shared timer. Launch does not create an independent per-task timer.
4. Update following-target position after scheduling, even if no cycle was due.

Disassembly at 0x080dbc0a..22 and 0x080dbcc0..d3 changes the x87 rounding control
to 0x0c00 before FISTP, then restores it. Ghidra's ROUND is truncation toward
zero here, not round-to-nearest. CPU division uses the signed divide-by-ten
sequence at 0x080dbca2..b1. Pause leaves last_cycle unchanged, so resuming after
a long pause produces one eligible cycle, not accumulated paused work.

The standalone transports these intervals with its monotonic UI clock and
explicit wrapping/rebase rules rather than copying gettimeofday adjustment or
signed timestamp overflow. That is a platform-clock adapter; it must preserve
the eligible-cycle/no-catch-up behavior in the supported interval. Tutorial
progression cannot run from every draw or from accelerated calendar increments.

## Work and priority policy

SvbCycle(int) 0x0817b060 visits list order and computes
`work * priority + accumulator`, storing the result to the wrapper's binary64
accumulator. It dispatches only if the computed result is strictly greater than
1. For finite positive values it passes `trunc(result - 1) + 1` work units to one
Tick call, then subtracts that count from the stored accumulator. Tutorial Tick
ignores the work count and makes at most one lesson transition.

Disassembly 0x0817b086..d4 confirms the strict comparison, x87 truncation control
and explicit binary64 store before comparison. The comparison/count can use the
still-live x87 intermediate, whereas subtraction reloads the stored double.
Do not replace that sequence with ceil, >= 1, calendar delta or a loop invoking
Tutorial once per work unit. Straight Lua double expressions alone do not prove
cross-platform equivalence at precision boundaries. T3a must characterize those
boundaries and implement narrowly scoped portable numeric operations if needed;
Do not assume a compiler's long double matches native x87 intermediate precision.

Native priority operations:

- On adding task N, reduce every previous priority p by p/N, assign the new task
  1/N and compensate afterward. Existing relative allocation is retained.
- On removing priority r with N survivors, add r*p*(N+1)/N to each survivor, then
  compensate. It is not an unconditional reset to equal shares.
- SvbChangePriority 0x0817b150 clamps the selected p+delta to [0,1] and records
  the actual change. Unless its no-redistribution flag is true, every other task
  receives `-(N/(N-1))*actual_change*other_priority`, through the same clamped
  operation with redistribution disabled.
- Increase/decrease callbacks at 0x0817c5e0/0x0817c670 request +/-0.2, compensate
  and update the interface.
- SvbCompensatePriorities 0x0817b380 sums in list order. Only when 1-total > 0.05
  does it add `(1-total)*p` to each priority, without further redistribution.
  This is a single pass, not normalization. Over-allocation is not corrected.

The add/remove implementations are 0x0817b590/0x0817b4b0. Disassembly confirms
Compensate's strict deficit-only comparison. For example, adjusting [.7,.3] by
+.2 at index zero produces approximately [.9,.18], not [.9,.1]. Clamping every
priority individually does not imply the sum must equal one. C++ integrity
checks must not silently add that game-policy constraint. Exact native floating
rounding remains an implementation/verification obligation in T3a.

Allocation and work rules belong in selected Lua; C++ supplies bounded ordered
transport, identity, validated values and any required numeric primitive. Do not
hide these policies in a hardcoded Tutorial class or an SDL callback.

## View, target and recreation

TitleClick selects the PID and sets follow-mouse true. TaskManager::Update calls
MoveTo(mouse_x+3, mouse_y, 0) while that selected task follows. Tutorial MoveTo at
0x080e2490 keeps fixed relative control offsets, updates a visible chapter menu
and raises its controls. Right mouse release in mouse() 0x08051640 clears the
selected target only while Game::IsRunning; it does not clear the stored follow
flag. Later selecting that task can move it again.

SetProgramTarget 0x080dbce0 forwards a nonnull object to a valid selected task's
SetTarget, records the last task, then clears selection. Tutorial inherits the
empty UplinkTask::SetTarget. C++ should validate generation and object lifetime
instead of exposing native pointers to Lua.

SvbHideTask/SvbShowTask at 0x0817ae50/0x0817aea0 call RemoveInterface/CreateInterface.
A CPU-column release at 0x0817c780 calls ShowTask, which only creates missing
controls; Tutorial CreateInterface returns when already visible. ShowInterface
0x080deda0 raises existing controls without resetting the rule.
SvbRemoveInterface/SvbCreateInterface at 0x0817b940/0x0817b9f0 remove/recreate all
task controls alongside the CPU columns. A hidden task still exists and can Tick.

Recreation calls RunTutorial(1,1), so it restarts the lesson rather than resuming
its old chapter. Native CreateInterface does not clear a previously set menu-mode
byte: recreating a hidden menu can leave a welcome caption with ticking disabled.
The standalone recreation event will reset menu mode coherently in the selected
rule, an explicit fix for inconsistent transient state. It will also release only
owned hints, as documented in T1a. Normal chapter/Next/objective policy stays Lua.

## Native save/restore and the required acceptance boundary

TaskManager::Save/Load at 0x080dbaf0/0x080dbb30 only write/read object markers.
They serialize no task list, priority, accumulator, target, tutorial cursor or
transfer buffer. Interface Save/Load at 0x08062fa0/0x08063010 dispatch through
the verified TaskManager vtable. Game::Load 0x0805af20 constructs a new Interface;
Interface's constructor 0x08063250 constructs TaskManager 0x080dc4d0, which calls
SvbReset. App::LoadGame 0x0804de90 also disconnects/resets the restored connection.
There is no task or tutorial reactivation on that ordinary load path.

Therefore the default lifecycle is explicit: saving does not stop live tasks,
but reloading drops them. A subsequent Tutorial launch starts at 1.1. Already
committed world/inventory/account/mail/mission state is separate. Do not invent
a restored cracking cursor, copied buffer or tutorial bookmark from native saves.

Initial tutorial/task instances can be transient, with null state_schema and
clearly documented restart behavior. Durable mission/world provider state still
requires the bounded, versioned persistence work in the plan. Enhanced resumable
tasks would need a distinct documented extension and compatibility contract.
The original L3 requirement is unchanged: a real persistent recurring game rule
must compare uninterrupted and restored consequences. Transient tutorial or task
cancellation cannot be counted as that proof or used to close the original plan.

This completes T1b recovery. Full tool-specific mechanics, exact portable
arithmetic and runtime checks belong to their implementation slices. No Windows/
macOS binary or native execution comparison is claimed by these Linux findings.

<a id="t3a1-implementation-follow-up-2026-11-10"></a>

## Tutorial task checks

[The task arithmetic ledger](task-arithmetic.md) now records the assembly's
exact evaluation/store order and the portable finite binary80 implementation.
Redistribution multiplies actual_change * other_priority first, then the
negative extended ratio; add/remove ratios and compensation deficits have
explicit double stores. The numeric helper is checked against exact rational
and independent x87 references. It adds no task or Lua policy yet. The ambient
FPU mode of a running retail process remains unmeasured; T3a2/T3a3 remain open.

## Standalone task view recreation

Fresh reads of the Linux binary identified above confirm that
`Svb_column_click` (0x0817c780) passes the row's PID to `SvbShowTask`
(0x0817aea0). `Tutorial::CreateInterface` (0x080e2850) returns when the window
is already visible. It calls `RunTutorial(1,1)` when creating the window.
`Tutorial::RemoveInterface` (0x080df3a0) tears down controls and menus while
the task stays alive. The separate `Tutorial::ShowInterface` (0x080deda0)
raises existing controls.

When the [CPU widget](../content/runtime.md#hud-cpu) requests `show`,
[HudCpu](../../src/app/hud_cpu.cpp) passes the live handle to
[Desktop](../../src/app/desktop.cpp) on row release. Desktop attaches a view
only for a current Tutorial task with no view. It also attaches missing views
on the first update after rebuilding around a live session. The daemon
prepares controls before invoking the selected rule's existing `recreate`
event. Default Lua resets to 1.1 and clears menu mode. A failed control
preparation leaves the hidden task available for retry. This adds no hide
button, target operation or save field. Tools that consume selected targets
remain in their own mechanic slices.

The synthetic replay covers visible row clicks, retry after a missing control
image, stale requests, hidden dispatch and Desktop reconstruction around the
same task. The native evidence comes from decompilation.
