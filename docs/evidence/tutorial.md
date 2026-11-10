# Tutorial recovery for planning

## Identity and scope, 2026-11-09

Read-only Ghidra inspection used project `/Users/alex/Uplink.gpr`, program
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base `0x08048000`, SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
MCP project information, program metadata and Program Information options agree;
Analyzed is true. Function responses reported saved revision
`1792877132011:770c9b27:3`, with no unsaved changes. No annotations, types or
program bytes were changed.

Manager status/instances identify the live Uplink GUI on port 8089. Doctor's
program check fails because it compares `/Linux/uplink.bin.x86` with the reported
basename `uplink.bin.x86`. MCP independently verifies the full project/program
identity above; this diagnostic mismatch did not prevent decompilation.

The standalone baseline is `50dcd14`. The ScummVM reference is clean at
`46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e`; its tutorial is also unsupported.
Nothing is imported from it. These findings support [the plan](../TUTORIAL_PLAN.md),
not an assertion that tutorial/task gameplay is implemented or matches all builds.

## Recovered entry and control flow

| Function | Address | Observed contract |
| --- | --- | --- |
| DialogScreenInterface::ScriptButtonClick | 0x08098820 | Runs the selected script before changing the remote page. Existing gateway evidence identifies Yes as script 43 followed by Links. |
| ScriptLibrary::Script43 | 0x0805f430 | Requests TaskManager::RunSoftware with Tutorial and version 1.0. |
| TaskManager::RunSoftware | 0x080dbd50 | Constructs the named software task, sets its version, registers it and selects it as target. Tutorial uses this common path. Admission/deduplication across callers needs further tracing. |
| Tutorial::CreateInterface | 0x080e2850 | Creates title, Skip, Close, text and Next controls, then starts chapter 1, step 1. |
| Tutorial::RunTutorial | 0x080e1ef0 | Stores chapter/step and dispatches to chapters 1, 2 or 3. |
| Tutorial::Tick | 0x080e2000 | Outside the chapter menu, asks HasCompletedCurrentSection; on true advances one step. Each call advances at most one step. |
| Tutorial::HasCompletedCurrentSection | 0x080ddd40 | Uses chapter/step-specific observations or the Next latch. |
| Tutorial::NextClick / NextDraw | 0x080e2e80 / 0x080e3080 | Click sets a latch only when Next is allowed; drawing also checks that flag. No caption-complete gate is visible here. |
| Tutorial::SkipClick / RunMenu | 0x080e3000 / 0x080dfc50 | Skip enters the chapter menu, clears highlights, disables Next and resets chapter/step to zero. It does not award mission completion. |
| Tutorial::MenuButtonClick | 0x080e2de0 | Leaves the menu and starts the selected chapter at step 1. |
| Tutorial::TitleClick / CloseClick | 0x080e3130 / 0x080e31d0 | Title selects the task to follow the pointer; Close removes the task. |
| Tutorial::RemoveInterface | 0x080df3a0 | Removes task controls and any chapter menu. Global highlight teardown still needs a complete lifetime trace. |

Offsets 0x1c/0x20 are the observed chapter/step; bytes 0x24/0x25/0x26 control
Next availability, the Next latch and chapter-menu mode respectively. These are
native observations, not a proposed C++ layout or Lua API.

## Chapter boundaries

| Chapter function | Address | Branches and required behavior |
| --- | --- | --- |
| Tutorial::RunTutorial1 | 0x080e14f0 | Steps 1..29; step 29 returns to the chapter menu. The tour covers daemon movement, Hardware, Memory, Status, Finance, software/CPU, clock, maps, mail and mission details. |
| Tutorial::RunTutorial2 | 0x080e03d0 | Steps 1..75; step 75 returns to the menu. The test hack includes purchases, a direct failed intrusion, trace monitoring, a bounced intrusion, file copying and mission reply/attachment/send. |
| Tutorial::RunTutorial3 | 0x080dfd10 | Steps 1..29; step 29 returns to the menu. Internal Services login, mission listing, Help and gateway upgrades are inspected. Purchasing a gateway is not a required completion gate in this chapter. |

These counts include the final menu-return branch, not just narrated steps.
The functions set catalog-boundary candidates, reveal durations, highlight
requests, Next flags and a few conditional skips/retries. Full strings and each
flag's inherited value must be inventoried before implementing a chapter.

Key gates recovered from HasCompletedCurrentSection:

- Chapter 1 waits for actual Hardware, Memory, Status and Finance panes, expanded
  map open/close, mail and mission details. Missing initial mail/mission can skip
  explanatory stages; a tour cannot assume notification index zero still exists.
- Chapter 2 checks connected/disconnected state and exact host/screen identity.
  Step 6 detects the wrong site and rewinds the logical step to 3. It checks
  Password_Breaker possession/running, Trace_Tracker version 2.0/running and
  software-menu visibility, rather than granting software itself.
- Route gates observe membership of InterNIC, public server, Internal Services
  and test machine. Several also accept a connection of size 1; later branches
  rewind to the route instructions. Preserve these native retry cases rather
  than requiring an invented exact route order everywhere.
- File-copy gates distinguish running, native FileCopier states 1 and 2, Memory
  visibility, the selected target program and possession of Uplink test data.
  State names and copying/storage effects need recovery in FileCopier itself.
- Submission gates inspect mission details, composer visibility, attached Data
  identity and return to local screen 0. They do not themselves prove that a
  correct mission was paid or that mail dispatch succeeded.
- Chapter 3 checks Internal Services host/login, mission-list screen, Help path,
  return to its main menu and gateway-upgrade screen. It does not require a
  new generated mission to exist before advancing from the list explanation.

Native addresses `0x0819427f` and `0x081942b0` were read back as `128.185.0.8`
and `128.185.0.4`. The other route literals are `458.615.48.651` and
`234.773.0.666`. Keep these native protocol values; they are not ordinary IPv4
validation inputs or localized display names.

## Task cadence and unresolved mechanics

TaskManager::Update at `0x080dbbf0` reads EclGetAccurateTime, checks roughly
100 elapsed milliseconds, then calls SvbCycle with gateway CPU speed divided by
10. EclGetAccurateTime at `0x08177bb0` derives milliseconds from gettimeofday.
Its wall-clock source is separate from game-calendar time. SvbCycle(int) at
`0x0817b060` visits wrappers in list order, adds allocated work to their double accumulator and invokes Tick after the accumulator exceeds
one. It subtracts dispatched work afterward. Registration/removal at
`0x0817bd00`/`0x0817b860` change priorities, interfaces and task ownership.

The decompiler's ROUND expressions need disassembly confirmation before defining
numeric semantics. Caller pause/speed gates, update order, initial priorities,
removal during traversal and save/load/recreate behavior remain open. Do not
replace this cadence with session-calendar time or elapsed-time catch-up without
evidence. CreateInterface starts at 1.1; mid-lesson resume is not established.

Tutorial captions mention prices, tracing, payment and ratings. They are not
proof of purchase accounting, password strength, trace speed/penalties, transfer
work or mission rewards. Recover software sales/catalogue, authentication,
PasswordBreaker, TraceTracker/security, FileCopier/DataBank and mission/mail
handlers in their implementation slices. Logs are discussed in chapter 2, but
this walkthrough does not require implementing a log-deletion exercise.

Only the retail Linux binary was inspected here. There was no native execution,
Windows/macOS tutorial comparison or standalone runtime test in this planning
slice. The full transition ledger, string inventory and mechanism contracts are
explicit remaining work, not inferred from an address list or narration.

## T1a complete transition/string ledger, 2026-11-09

[The transition index](tutorial-transitions.md) covers all 133 native step
branches. [The JSON inventory](tutorial-steps.json) records 141 entry variants,
150 unique original captions/control strings, native string addresses and UTF-8
hashes, exact reveal durations, explicit/inherited Next and latch writes,
ordered highlight effects, cursor redirects and completion predicates.
Catalog IDs are proposed semantic names; nothing is registered in a runtime pack.
Original text remains Introversion Software text, not GPL-relicensed content.

Entry effects were cross-checked by executing temporary normalized copies of the
three decompiled chapter functions against observation/recording stubs: all
steps, both incoming Next values, both incoming latch values and each distinct
mail/mission/connection/route branch. This is a structural extraction aid, not
native binary execution or gameplay validation. Pointer carriers were widened
for the local extraction process; it establishes no native numeric ABI. All
extracted strings were independently matched to NUL-terminated bytes in the
hash-verified ELF load segments. Completion predicates were transcribed from
HasCompletedCurrentSection and checked against its disassembly. REPE CMPSB and
SETZ paths confirm equality, including the terminator in the fixed-length Help
and host comparisons; Help/ is an exact screen name here, not a path prefix.

Important implementation contracts:

- Next draw/press/hover/release depend on byte 0x24. Next release sets byte 0x25;
  it does not advance the cursor directly. Tick advances once when the current
  predicate succeeds and chapter-menu byte 0x26 is false. Caption completion is
  not a Next gate. The inventory's tick guard applies before step predicates.
- Entry writes marked inherit really retain prior values. Preserve those values
  across entry, and evaluate the predicate using any redirected cursor. Do not
  infer button availability from an instruction's prose or reveal duration.
- 1.22 has welcome-at-index-zero and generic-mail variants. Its predicate is
  local email screen OR Next latch. 1.23 skips to 1.24 if mail is empty; 1.25
  skips directly to 1.28 unless the first mission has employer Uplink.
- 2.4 produces no new caption or flags when already disconnected. 2.6 at the
  wrong host presents retry text and stores cursor 2.3, so Next leads to 2.4.
  2.46/47/48 with a route of size 1 immediately re-enter 2.43. Route gates at
  2.45/46/47 accept their required node OR that size-1 reset state.
- DataBank::ContainsData at 0x08112ea0 accepts a matching title with version at
  least the requested version, or a negative stored version. Thus 2.36 does not
  require exactly Trace_Tracker 2.0. The predicate retains that native exception.
- 2.69 observes local screen 0, not delivery/payment. The following narrative
  must not implement or substitute for mission evaluation. 3.5 advances by Next,
  not by the presence of generated work. None of the chapter-menu choices require
  completing an earlier chapter.

RunMenu sets chapter/step to zero, disables Next, marks menu mode, clears the
caption immediately and calls EclSuperUnHighlightAll. Menu labels and tooltips
come from CreateMenuInterface at 0x080df670; either label in each row starts
that chapter at step 1. Disabled Next input/draw paths were checked at
0x080e2e80/0x080e2f00/0x080e2f80/0x080e3080.

CloseClick removes the task. SvbRemoveTask calls interface removal before task
teardown. Tutorial/UplinkTask/Task destructors at
0x080e3240/0x080e5380/0x0817ab60 do not clear global highlights.
The Tutorial vtable at 0x081a8328 confirms offset 0x14 is RemoveInterface.
EclRemoveButton at 0x081790e0 clears that removed button's highlight and named
animations; it does not clear hints on surviving HUD/remote buttons. Native Close
can therefore leave those hints behind. The standalone lifetime adapter will
release only the closing tutorial's hints on Close/error/session retirement and
menu entry, preserving other owners. This deliberately fixes leaked presentation
state instead of copying a global cleanup hazard. It is not a new Lua UI API.

T1a is complete as recovery documentation. T1b still owns native scheduling,
priority arithmetic, pause/speed, target movement and session save/load/recreate
contracts; the underlying purchase/security/copy/mission implementations remain
in their later slices. No standalone tutorial code or parity claim follows from
this ledger alone.
