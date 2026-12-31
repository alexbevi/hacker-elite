# Firewall Disable

## Reference and native contract

Read-only recovery uses project `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base 0x08048000, SHA-256
ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d. The existing
verified connection remains on that reference. Responses retain revision
1792877132011:770c9b27:4, unsaved false. No database mutation or native execution
was performed.

| Function | Address | Contract |
| --- | --- | --- |
| FirewallDisable::FirewallDisable | 0x080c4a30 | Construct a task with idle phase zero. |
| FirewallDisable::GoClick | 0x080c4aa0 | Capture the current endpoint, enter analysis, clear work and set all-system count times 40. No login check. |
| FirewallDisable::Tick | 0x080c4500 | Hidden work deferral, endpoint retirement, one work unit per admitted call, analysis/disable transitions and terminal retirement. |
| FirewallDisable::SetTarget / ProxyDisable::SetTarget | 0x080c3bf0 / 0x080d7210 | Ignore DataBank targets; task-manager completion still clears explicit selection. |
| FirewallDisable::CreateInterface | 0x080c4160 | Native Go, passive border/progress and Close controls. |
| FirewallDisable::ProgressDraw / BorderDraw | 0x080c4cb0 / 0x080c4e70 | Existing disable-tool bar and border drawing. |

Go does not immediately clear the old caption or width. A visible active Tick
first rejects a changed endpoint. Analysis advances by one regardless of its
units argument. At the crossing call it enters disabling, clears work and sets
all-system count times 80, then requests BeginTrace if a Monitor is running.
That call does no disable-phase work. Disabling likewise advances by one per
admitted call and visits systems in index order only at its crossing.

Eligible systems are nonnull type 2, enabled and unbypassed. A level no greater
than the stored binary32 tool version is disabled; each successful disable then
requests BeginTrace when a Monitor is running. Higher levels set failure while
retaining earlier successful disables. Other systems are unchanged. No eligible
Firewall succeeds. The default rule may therefore return a partial disable and
failure together. The [Proxy rule](proxy-disable.md) differs in system type,
50/100 budgets and its absence of disable-phase trace requests.

The level comparison at 0x080c4803..0x080c480e uses FILD for the integer level
and FLD for the float version before FUCOMPP. Bar calculations at
0x080c463e..0x080c466b and 0x080c4734..0x080c4767 divide integer counters in
x87, multiply by binary32 40/80, add 40 in phase 2 and explicitly truncate.
There is no intermediate binary32 quotient store. Rendering remains C++ work.

Success/Failed uses caption reveal and records time(NULL)+2. A later visible
admitted Tick removes the task only after strict greater-than comparison.
Hidden controls defer endpoint and terminal checks. Close does not enable systems
or change codes. The [shared live task contract](../content/security.md#playable-security-disabling-tools-on-canonical-targets)
defines checked retirement and the selected timing rule.

The controls use firewalldisable_title/border/progress/close instance names and
bounds 265,422,20,15; 285,422,120,15; 285,423,0,13; 405,423,13,13. Go uses
software/go.tif. The native title is Firewall Disable; tooltips describe disabling
firewalls, progress and closing the disabler. Border/progress have null pointer
callbacks, so palette branches do not establish hover behavior.

## Selected rule and limits

Selected tasks.firewall-disable uses the same C++
[SecurityDisableRule](../../src/game/security_disable.h) adapter as Proxy Disable,
with independent behavior selection. The [canonical API](../content/file-tools.md#security-disable-work-candidates)
defines immutable captured reads and owned work/outcome/ordered-index/trace
results. Lua owns 40/80 budgets, one-unit advancement, type/version eligibility,
partial failure and trace requests. C++ owns bounds, activation and lifetime;
this rule cannot publish flags, grant authority or navigate.

The default aggregates disable-phase BeginTrace calls into one trace request.
Only type-2 systems change, so Monitor eligibility is unchanged; BeginTrace is
idempotent while tracing and does not reset the deadline. No native draw, flag
change or timer occurs between those requests. This preserves their observable
result through the existing checked publisher. Dense vectors omit native nullable
array slots, and bounded valid fields reject unsupported native overflow. A zero
budget still requires one call. There is no RNG, resource, financial or UI host.

[Independent checks](../../tests/proxy_disable.cpp), selected with --firewall by
[the fixture driver](../../tests/proxy_disable.py), compare all-system budgets,
zero/crossing work, ignored units, fractional version boundaries, eligible and
unrelated types, disabled/bypassed systems, Monitor combinations and partial
failure. Separate custom providers change budgets, work, type selection and trace
requests. Invalid declarations, values, host ordering, duplicate indices, errors,
budgets, heap and cancellation check failure retirement without fallback.

## Live task and controls

[SecurityDisableTask](../../src/game/security_disable_task.cpp) and
[the progress adapter](../../src/app/progress_tool_panel.cpp) share the
recovered lifecycle with Proxy Disable. Installed Firewall_Disable launches its
selected rule and native firewalldisable_ controls through Security category 3.
C++ owns visible admission, endpoint checks, Go restart, progress conversion,
caption reveal, strict terminal retirement and checked security publication.
Accepted flags use the existing save representation; task/view state is transient.
No Lua export, host, schema or runtime contract changes in the live wiring.

DataBank targeting follows TaskManager::SetProgramTarget at 0x080dbce0. It
calls the selected task's vtable slot +0x20, then records last-target completion
and clears selection. Firewall's slot at 0x081a2a88 points to its no-op SetTarget.
The shared C++ dispatcher returns Ignored for both disablers without changing
work, flags or Data.

Seven English IDs use firewall-disable.ui for the title, go/progress/close
tooltips and success/failed captions, plus desktop.software.program.firewall_disable.
Their native source is CreateInterface/Tick above; the raw installed title comes
from the existing software catalogue. Display text does not choose rules or IDs.

[The task driver](../../tests/proxy_disable_task.py), selected with --firewall,
checks default/custom launch, one-unit phases, partial flags, trace requests,
hidden/endpoint/timer lifetime, stale/failing publication, Go restart, ignored
DataBank targets, zero work, caption failure, passive controls and generated
Desktop input. A fresh process
restores accepted flags without recreating a task or writing the save. Proxy
runs the same lifecycle checks independently.

The [paid ALL-theft journey](all-file-theft.md#paid-desktop-continuation)
(`all-theft-protected-journey-contract`) composes the Firewall tool with
denied and accepted file targeting, generated protected sources,
default/custom job outcomes and saved paid/recurring
continuation. These synthetic checks do not establish physical input, audible
output, native startup or full gameplay parity.
