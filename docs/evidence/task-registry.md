# Shared task registry and session dispatch

## Native basis, 2026-11-10

The standalone baseline is abfaf4b. Fresh manager/MCP identity checks verify
project Uplink, `/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base 0x08048000,
6710 analyzed functions and imported SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
The saved revision remains 1792877132011:770c9b27:3, unsaved false. Manager sees
the ready Uplink GUI. Doctor retains its known path/basename mismatch, while
exact-path reads succeed. No Ghidra mutation or retail process execution ran.
[Six source files](../source-revisions/2026-11-10-task-registry.json) were compared
read-only. The source still reports Tutorial unavailable; no implementation is
imported.

Fresh decompilation covers SvbCycle 0x0817b060, SvbRegisterTask 0x0817bd00,
SvbRemoveTask 0x0817b860, SvbReset 0x0817bdd0, TaskManager::RunSoftware 0x080dbd50,
Update 0x080dbbf0, constructor 0x080dc4d0, Save 0x080dbaf0 and Load 0x080dbb30,
SWInterface::SoftwareClick 0x080812f0, Tutorial::Initialise 0x080ddcc0 and
CreateInterface 0x080e2850. Full cycle/register/remove disassembly confirms
ordering; the [lifecycle ledger](tutorial-task-lifecycle.md) supplies the wider
caller/save/target mapping. [CPU policy](task-cpu-policy.md) and
[arithmetic](task-arithmetic.md) retain numeric boundaries and their limits.

## Recovered order and safety adapters

SvbCycle 0x0817b070..f5 reads the live list entry and length on every increasing
index. It stores accumulated work at 0x0817b08f before one Tick at 0x0817b0c7,
then subtracts the count from that wrapper at 0x0817b0ca..d4. Priorities can
therefore change before a later task is evaluated. A removed earlier/current
entry shifts the next entry behind the incremented index; an appended entry can
be visited later in the same cycle. Native post-Tick wrapper access can dangle.
The standalone preserves the live-index traversal, retains the current entry
through its callback and publishes remainder only to the same surviving handle.
It does not reproduce freed-pointer access or SvbReset's traversal leaks.

Registration appends zero work/priority, redistributes, updates CPU controls,
calls Initialise, then creates the view if the CPU interface is visible.
Tutorial Initialise is empty; CreateInterface starts chapter 1. The standalone
headless Tutorial constructor prepares its initial selected rule before registry
publication. Actual view creation/hide/show/recreation remains later wiring.
No default hidden-interface parity is claimed here.

RunSoftware constructs by canonical name, sets the requested version, registers
and selects the task. It does not deduplicate names or verify installed files.
SoftwareClick separately checks live canonical title and finite exact float
version. GameSession retains that admission boundary. Its direct Tutorial path
uses Script43's 1.0 request without an installed-file check. Unknown/unsupported
software never reports success. Tutorial construction is an engine capability;
the recovered software catalogue/pricing still belongs to later Lua work.

TaskManager initializes its shared timestamp to zero. Update has one due-cycle
branch, samples time again after dispatch, and has no catch-up loop. The new
clock adapter transports monotonic uint32 samples, preserving ordinary wrap and
paused elapsed time. It saturates the input interval and rebases backward or
half-range-ambiguous jumps without granting work. Selected Lua chooses cadence,
budget and pause behavior. Empty due lists still consume the timestamp.

TaskManager Save/Load writes no tasks, priorities, work, targets or rule cursors.
Save leaves live tasks alone; a new interface/manager on restore drops them.
GameSession therefore prepares an empty registry before publication, preserves
the old one on failure, and cancels all old payloads only on successful handoff.
Reset, successful logoff and destruction also cancel them. Relaunch starts a new
Tutorial at 1.1. No task state or process timestamp enters session records.

## Standalone mapping and failures

[TaskRegistry](../../src/game/task_registry.h) owns ordered entries with uniquely
owned Task payloads. Owner/instance handles survive vector movement and cannot
address another registry or a later instance. Duplicate names and first-name
lookup retain native ordering. Launch/explicit selection retains one current
handle; removing that task clears selection. Object targeting and view movement
remain outside this checkpoint.

GameSession retains its registry across update so a task can reset the session
without deleting its executing stack. The registry retains only the current
entry across self-removal. Cancellation invalidates work immediately; destruction
waits until that callback returns. GameSession and selected content outlive their
Tutorial contexts. No widget pointer or task object is exposed to Lua.

The registry consumes selected tasks.cpu-policy candidates and invokes selected
tutorial.progression through independent TutorialProgression payloads. Typed
pane/map inputs and actual message/mission references reach each eligible Tick;
Tutorial ignores work units. UI intents cannot inject Tick. Existing primitive
exports/hosts, all eight scripts, base 0.97.0/runtime v97 and saved formats stay
fixed. Previous v97 records remain compatible without conversion.

A task callback failure removes that task, reports its error once and consumes
the due timestamp. Already completed callbacks remain committed; survivors resume
at the next due boundary. CPU-provider failure freezes dispatch without fallback
or retry. Post-dispatch clock failure freezes it too, preventing replay of
completed work. Reentrant update rejects. Caller/handle errors reject before rule
execution. These are per-operation/callback guarantees, not whole-cycle rollback.
Inactive registries reject Tutorial intents and new launches before entering Lua.

## Checks and remaining work

[The contract](../../tests/task_registry.py) exercises actual registry/session
dispatch. It checks live priority changes, pre/post-Tick state, self/earlier
removal, same-cycle append, duplicates, selection, stale/foreign handles, empty
cycles, pause/stalls, clock wrap/rebase, reentrancy, post-clock failure, selected
CPU/task errors and callback-safe reset. Real selected Tutorial tests cover
strict work boundaries, one transition per Tick, typed observations, independent
cursors, save success/failure, restore preparation/cancellation/handoff, relaunch,
recreation and logoff. The installed custom CPU and Tutorial examples run together
and change actual dispatch/rule outcomes through the same APIs.

Build, focused regressions, installed default/custom checks, unchanged v97 save
load and source/inventory checks are recorded in [historical slice log](../STATUS.md#historical-checks).
Local execution is Intel macOS/AppleClang only. No hosted CI, Linux/GCC,
Windows/MSVC, Apple Silicon or retail process execution ran for this slice.

Desktop does not yet feed the registry its clock/observations. CPU columns,
view/target lifecycle and the visible Tutorial launcher/daemon remain T3a3b/T3b.
Headless checks establish no physical-input, visual/audio, full tutorial or
durable recurring-gameplay/save/restart parity. Both plans remain open.
