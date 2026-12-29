# Selected session clock

The selected clock advances game time before Desktop services the world.
[Scheduled generation](ordinary-missions.md#ms5a-scheduled-generation) records
the mutable event head and shared scheduler. The current
[pack contract](../content/sessions.md#implemented-m9d-session-clock) owns the API.

## Native identity and observations

Fresh manager status/instances/doctor and exact MCP metadata identify
`/Users/alex/Uplink.gpr`, `/Linux/uplink.bin.x86`, x86:LE:32:default, gcc,
base 0x08048000, 6,710 analyzed functions, imported/on-disk SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
PID 9614 holds Uplink.rep. Doctor retains the basename/exact-path mismatch; exact
MCP project/program queries succeed. Saved revision `1792877132011:770c9b27:3`
has no unsaved changes. No Ghidra mutation or native runtime execution was performed.

| Fresh native read | Proven behavior |
| --- | --- |
| Date::Update, 0x08121e00 | Disabled flag returns. Normal speed advances one second after >1000 ms. Other supported speeds advance after >150 ms. Speeds 2/3/4 propose 303/3903/86583 seconds. No catch-up loop. Successful step samples accurate time again into last tick. |
| Date constructor / Load, 0x08121da0 / 0x08121850 | Constructor sets last tick zero. Load reads calendar/enable fields but not last tick. |
| Game::SetGameSpeed, 0x0805a570 | Assign speed without resetting Date's last tick. |
| Game::Update, 0x0805ab80 | At speed >0 update world, view and interface in order. Wall-time autosave is separate. |
| World::Update, 0x081702f0 | Update Date before world trees, scheduler/plot work and later interface updates. |
| Date::AdvanceSecond/Minute/Hour/Day, 0x081213b0 / 0x081212d0 / 0x08121210 / 0x08121130 | Carry at 60 seconds, 60 minutes, 24 hours and 30 days. |

Date::Update disassembly confirms CMP 0x3e8 / 0x96 followed by signed JLE.
The x87 control word selects truncation toward zero before FISTP; the decompiler's
ROUND notation is not round-to-nearest. Standalone accepts caller-supplied uint32
SDL milliseconds and wrapping subtraction, following the source engine's portable
tick contract rather than claiming native signed-overflow or sub-millisecond parity.
The source samples now once per frame; native samples again after advancement.

Accelerated native time also consults EventScheduler::GetDateOfNextEvent. A due
boundary can clamp/advance the date and force World::ForceNextUpdate. The
[scheduled-generation recovery](ordinary-missions.md#ms5a-scheduled-generation)
records the implemented head mutation and dispatch order. Serial UINT32_MAX
saturation is standalone storage policy.

The session clock uses strict thresholds, one admitted step, a transient
last-tick value, a boot gate and saturation. The selected rule chooses game time;
C++ owns deterministic dispatch and accepted publication.

## Very Fast dispatch

Read-only recovery on 2026-11-19 rechecked the identity above and saved revision
`1792877132011:770c9b27:4`. HUDInterface::SpeedButtonClick at 0x0806bc40 selects
the control index directly. The visible Very Fast control is speed 3, with a
3903-second proposed step after strictly more than 150 ms. Speed 4 is the separate
hidden 86583-second mode. Date::Update, World::Update and
EventScheduler::Update at 0x08169ce0 retain the thresholds, strict event boundary,
world gate and bounded dispatch described above. Increasing the step or adding
catch-up iterations would change those rules.

The live C++ world-update path avoids complete-world copies, repeated validation
and Desktop replacement views when recipient queues are known empty and no event
is strictly due. It still evaluates selected security progress and publishes its
world cursor. Lightweight proposals check the captured speed before publication.
Pausing before the reply rejects the proposal without advancing the cursor or
consuming RNG, and resuming can prepare the same due tick again. Unknown
mail/schedule history, inactive rules, pending recipient mail, due events and
caught effects retain the full checked path.

The accelerated empty-sweep regression compares complete world/RNG state with
the full captured-dispatch path under default/custom security rules. Clock and
Desktop checks cover thresholds, event-head limits, actual dispatch and view
publication. Synthetic timings do not establish the interactive rate of an
arbitrary saved world or native runtime parity.

## Insertion after a fast-clock shift

Linux `Date::Update` (`0x08121e00`) mutates the pending head's date
in place. `EventScheduler::ScheduleEvent` (`0x08169de0`) scans from
the first row and inserts before the first strictly later date. It
leaves the existing rows where they are. A new event at the old deadline
can therefore go ahead of the shifted event, and an older event with
that same deadline can remain behind it. `UpdateProcessEvents`
(`0x08169b70`) detaches only the prefix strictly before the current
date, so the shifted event holds back that older row at equality.

`EventScheduler::Save` (`0x08169d40`) writes list order, and
`EventScheduler::Load` (`0x08169d90`) restores it through `LoadLList`
(`0x08057aa0`) without inserting by date. These Linux reads used
Ghidra revision `1792877132011:0c9fe5fc:3`.

A windowed macOS 1.6.9 probe staged two tied scenes on a private save.
It used `Date::AdvanceSecond` at `0x1000f44a0` on the first event's date,
then inserted a third scene at the original deadline through
`0x100142270`. Reload retained the third scene, the shifted scene and
the older tie in that order. The scheduler at `0x1001427f0` left all
three pending at the original deadline, ran only the third scene one
second later, and ran the shifted scene and the older tie the following
second. The probe staged the clock mutation and checked the window flags
through SDL. Ghidra macOS revision `1792887617858:aebc3458:3`.

The standalone clock check advances the real queue head, inserts a new
tie and reopens a saved copy. At the original deadline nothing runs.
One second later only the inserted scene runs. The following tick runs
the shifted scene before the older tie. The fixture uses synthetic
scene effects to observe dispatch order. The record check preserves that
queue in body 138 and reopens earlier supported orderings with their
existing body. Invalid dates and duplicate insertion IDs still reject.

## Pack and ownership mapping

[Default Lua](../../packs/hacker-elite/src/game/session/clock.lua) implements
`org.hackerelite.base:session.clock` through session-clock-v2. It owns the
pace/pause and event-head decisions. Its scoped step host declares a candidate;
C++ validates and publishes it. It owns no display strings. Custom providers
replace it through normal ContentSet selection.
[The pack guide](../content/sessions.md#implemented-m9d-session-clock) specifies inputs,
zero/positive effects, failure semantics and transient state.

[SessionClock](../../src/game/session_clock.cpp) owns the selected VM and last tick.
It validates speed/result bounds and changes only the date after a successful call.
A positive result consumes now even at saturation; zero preserves the boundary.
Provider error, wrong type/range, budget or cancellation freezes the instance and
throws once. No default rule or per-frame retry follows failure.

SessionOpening prepares the clock before publication. GameSession adopts state
and clock only after freshness checks or successful save; old ownership survives
failure. Reset destroys both. Restore keeps saved date/speed but starts a new clock
boundary/VM. The clock never consumes RNG, delivers content, changes generation or
writes records. The default [frontend update plan](../content/runtime.md#frontend-update-order)
calls the opening and session clock owners before the screen phase. Native
checks gate the live clock on completed boot and a ready Desktop world owner.
Desktop presents clock failures.
[HUD controls](hud-header.md) own player speed/pause selection.

## Checks and limits

The asset-free contract checks equality/strict deadlines, every supported speed,
30-day calendar carry, one late step, pause/resume without boundary reset, unsigned
millisecond wrap and saturation consuming its boundary. Custom pace and silence
are checked separately from recovered defaults. Wrong types/ranges, absent feature,
wrong signature, forbidden host, infinite loop, module failure, invocation failure
and cancellation test failure without fallback.

Prepared-owner checks cover boot-incomplete suppression, save-before-publication,
date/RNG/generation/delivery preservation, restored date/speed with a fresh boundary,
no repeated initialization, failed clock preparation retaining the live owner,
read-only clock updates and reset. Synthetic profile bytes/timestamps verify storage
preservation. No retail data, native World streams or personal saves are used.

Clock checks do not establish native runtime timing, complete world simulation,
audible or raster parity. Executed checks belong in Git and task handoffs.
