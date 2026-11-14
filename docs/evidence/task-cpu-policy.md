# Selected Lua task CPU policy

## Native basis, 2026-11-10

The standalone baseline is 5ad727b. Fresh read-only manager/MCP checks verify
Uplink.gpr, program `/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, image base
0x08048000, 6710 analyzed functions and imported SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
The saved revision remains 1792877132011:770c9b27:3, with no unsaved changes.
Manager status/instances identify the ready Uplink GUI. Doctor's known
basename/full-path mismatch does not prevent exact-path reads. No Ghidra
mutation or retail process execution occurred.

Fresh decompilation and full disassembly cover these functions:

| Function | Address | Recovered policy |
| --- | --- | --- |
| Game::Update | 0x0805ab80 | Positive game speed gates world/view/interface updates; task work is not multiplied by speed. |
| TaskManager::Update | 0x080dbbf0 | Truncate elapsed wall-clock milliseconds, require >99, dispatch CPU speed / 10 once, then store a fresh truncated timestamp. No catch-up loop. |
| SvbCycle | 0x0817b060 | Live extended total >1, one Tick with truncated count, then subtract count from the stored double. |
| SvbChangePriority | 0x0817b150 | Clamp individual fractions, redistribute actual delta with the recovered multiplication order. |
| SvbCompensatePriorities | 0x0817b380 | List-order stored sum and one deficit-only correction pass above 0.05. |
| SvbCalculatePriorities_Remove | 0x0817b4b0 | Redistribute the removed share across survivors, then compensate. |
| SvbCalculatePriorities_Add | 0x0817b590 | Store 1/N once, reduce existing shares, assign the new share, then compensate. |
| Svb_increase_click | 0x0817c5e0 | Change by stored double +0.2, compensate and update CPU controls. |
| Svb_decrease_click | 0x0817c670 | Change by stored double -0.2, compensate and update CPU controls. |

The [task lifecycle](tutorial-task-lifecycle.md) supplies reachable Interface
ordering, clock source and ownership. The [numeric ledger](task-arithmetic.md)
fixes each explicit store and intermediate operation. Source HUD was compared
[read-only](../source-revisions/2026-11-10-task-cpu-policy.json); no source
implementation is imported.

## Arithmetic and timing decisions

Disassembly 0x080dbc0a..22 truncates elapsed time toward zero before comparing
against 99. At 0x080dbca2..b1, signed divide-by-ten arithmetic supplies the cycle
budget; 0x080dbcbb..d3 samples time again after dispatch. For supported nonnegative
integral inputs, the selected Lua rule therefore requires elapsed >=100 and
uses cpu_speed // 10. Pause yields no cycle; all positive speeds share the same
rate. A due zero-budget cycle is distinct from a non-due result. There is no
elapsed multiplier or loop. Shared timestamp transport/publication remains
T3a3, including monotonic wrapping/rebase and the resume/empty-list cases.

Allocation and per-task work use T3a1's finite binary80 operations. Lua chooses
the formulas and explicit double stores. C++ supplies only numeric operations
and checked input/output. In particular:

- Redistribution first multiplies actual_delta * other_priority, then multiplies
  by the separately calculated negative N/(N-1) ratio. The decompiler's apparent
  left association loses this boundary. With N=10, delta=double 0.2 and other
  priority 0x1.405f71b3d83bfp-2, the correct delta is
  -0x1.1cc69df531fc6p-4; the other association gives -0x1.1cc69df531fc7p-4.
- Lower clamping calculates 0 - old_priority, preserving positive zero for a
  positive-zero old value. It is not unary negation at that boundary.
- Compensation does not normalize an over-allocated list. A +0.2 change to the
  first of [0.7,0.3] can leave a sum greater than one.
- Work compares the live extended total, stores accumulated work before the
  eventual Tick, and subtracts from that stored double afterward. Tutorial still
  advances at most once per eligible Tick, regardless of its work count.

The chosen arithmetic profile is 64-bit-significand nearest-even. Exact-rational
and independent x87 checks establish that profile. The ambient control word of
a running retail process remains unmeasured. These results do not establish
native runtime parity or other native-build equivalence.

## Standalone and content mapping

`org.hackerelite.base:tasks.cpu-policy` requires task-cpu-policy-v1 and null
state_schema. The [public contract](../CONTENT_PACKS.md#task-cpu-policy) defines
three exports: cycle, allocate and work. [TaskCpuPolicy](../../src/game/task_cpu_policy.h)
activates the selected provider through ContentSet::activate and returns checked
candidates. Four context hosts read priorities or stage cycle/priority/work
outcomes. Ten numeric hosts expose expiring integer references to finite extended
values through [ScriptExtendedMath](../../src/scripts/extended_math.h).

The [default script](../../packs/org.hackerelite.base/scripts/task_cpu_policy.lua)
owns cadence, budget, +/-0.2 adjustment, add/remove redistribution, compensation
and work eligibility/count. It emits explicit nil after each complete outcome.
Input rows remain immutable during invocation; allocation preserves existing
accumulators and list order. Numeric IDs never reset within their owner, so a
retained Lua local cannot alias a value from a later call. No scratch value or
VM heap is saved.

C++ enforces at most 256 tasks and 16384 numeric scratch values per invocation.
These are standalone resource bounds, not recovered native caps. Individual
priorities must be finite [0,1], accumulators finite [0,INT32_MAX], and budgets/
work counts nonnegative signed-32. Complete staged output publishes only after
the selected export, type/budget checks and cancellation checks succeed. Missing,
duplicate, out-of-phase or invalid output fails. A selected failure retires the
instance and never invokes a default fallback. Bad caller input rejects before
execution without poisoning a valid instance.

Base 0.97.0/runtime v97 add this eighth game-rule provider and its fourteen
hosts. API 1, other rule signatures, catalogs and saved fields/formats stay
fixed. v96 profiles/sessions reject unchanged. Translation-only contributions
preserve gameplay identity. No player-visible text is introduced by this rule.

The [installed custom fixture](../../tests/fixtures/rule-packs/org.example.cpu-policy/manifest.json)
uses the same API. It grants a new task all CPU, leaves other allocation events
unchanged, uses a 5 ms cadence and CPU-speed/5 budget, and doubles per-task work.
These are deliberate custom differences, checked separately from default policy.

## Checks and remaining work

[The focused driver](../../tests/task_cpu_policy.py) compares full double bits
for 434 allocation cases and 505 work cases against exact Fraction references.
It covers clamp/compensation boundaries, stored-versus-live work, the fixed
redistribution counterexample and maximum-size default calls within VM budgets.
Cycle checks cover pause, all supported positive speeds, 99/100 ms, long elapsed
inputs, signed-32 budget limits and due-zero-work. Custom cadence/rate/allocation/
work, translation identity, retained-owner lifetime, primitive types, module/
publication errors, stale numeric IDs, arithmetic/resource budgets, cancellation
and failure latching also pass locally.

The full build, focused CTest regressions, installed default/custom driver,
asset-free app smoke, v96 unchanged rejection and source/inventory checks are
recorded in [historical slice log](../STATUS.md#historical-checks). Local execution is Intel macOS with
AppleClang only. CI configuration adds installed script/example checks; hosted
Linux/GCC, Windows/MSVC and macOS jobs were not run for this slice.

There is no registry, live scheduling, CPU control wiring or visible Tutorial
daemon yet. T3a3 must publish each task's accumulated state before one callback,
apply the remainder only while that same task survives, observe current list
state before the next task, and own session reset/load teardown. T3b supplies
the daemon/launcher. Headless policy and shell smoke do not prove physical
input, visual/audio parity, full tutorial completion or the separate durable
recurring-gameplay/save/restart acceptance. Both plans remain open.
