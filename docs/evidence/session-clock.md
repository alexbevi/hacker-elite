# Selected session clock

M9d supplied clock advancement before the minimum Desktop entry slice. Boot was
incomplete at that checkpoint. [MS5a](ordinary-missions.md#ms5a-scheduled-generation)
now extends the clock with the native mutable event head and shared scheduler;
the no-event API and checks below describe the earlier implementation.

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
boundary can clamp/advance the date and force World::ForceNextUpdate. This slice
implements only the no-next-event branch; no native scheduler/world simulation is
implied. Serial UINT32_MAX saturation is standalone storage policy.

The [four-path source comparison](../source-revisions/2026-11-03-session-clock.json)
records clean HEAD 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e and references
GameSession::updateClock/open/reset, controller timing/lifecycle and clock regression
contracts. Source clock uses strict thresholds, one step, zero transient last tick,
boot gate and saturation. No extra ScummVM backend is copied. Existing standalone
GameSession notices remain; the new rule/adapter extend those owners.

## Pack and ownership mapping

[Default Lua](../../packs/org.hackerelite.base/scripts/session_clock.lua) implements
`org.hackerelite.base:session.clock` through session-clock-v1 and exactly
advance(speed, elapsed) -> integer. It owns the pace/pause rule and has no hosts or
display strings. Custom providers replace it through normal ContentSet selection.
[The pack guide](../CONTENT_PACKS.md#implemented-m9d-session-clock) specifies inputs,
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
writes records. Frontend calls it before screens, gates through bootComplete and
records a static failure diagnostic without user/script text. M11 must supply the
actual desktop and player-facing failure/speed/pause controls.

Base 0.23.0/runtime v23 declare the new execution contract. Earlier v22 gameplay
records fail compatibility unchanged; there is no conversion or identity rewrite.
API 1, wire versions, Lua/numeric patches and dependency/toolchain pins stay fixed.
Catalog-only changes remain gameplay-compatible. No persistent Lua-state transport
or event API is introduced.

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

Exact build, test and installed-content results are recorded in
[historical slice log](../STATUS.md#historical-checks). Configured Linux/GCC, Windows/MSVC and
macOS/AppleClang CI include this contract against installed base/ICU; remote jobs
were not run. Local checks do not establish other OS/minimum-compiler execution,
native runtime timing, full scheduler/gameplay, audible or raster parity. Desktop,
boot completion, speed/pause UI, autosave/logoff and provider-state transport remain
separate work. The original checkout and captured source bytes remain unchanged.
