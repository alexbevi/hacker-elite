# Trace Tracker observer

## Native reference

Read-only recovery uses /Users/alex/Uplink.gpr, exact /Linux/uplink.bin.x86,
x86:LE:32:default/gcc, base 0x08048000 and analyzed revision
1792877132011:770c9b27:3, unsaved false. Imported/disk SHA-256 is
ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
Manager status/instances/doctor identify ready PID 9614; doctor retains the
known basename/exact-path mismatch. Exact MCP calls resolve this program.
No native execution or annotations were performed.

| Qualified function | Address | Contract |
| --- | --- | --- |
| TraceTracker::TraceTracker | 0x080dd6a0 | Previous cursor, prediction, next beep and interval start at -1; caption time 0; audio enabled. |
| TraceTracker::Tick | 0x080dcd30 | Return when hidden. Observe connection; ignore work count. Preserve prediction until active cursor changes; schedule beeps and throttled captions. |
| TraceTracker::CreateInterface / MoveTo | 0x080dca00 / 0x080dd430 | Passive 100x13 display at 25,300; Close at x+100 and audio at x-20. Move to width-115,height-15 over 500 ms. |
| TraceTracker::AudioClick / AudioDraw | 0x080dd760 / 0x080dd8a0 | Toggle audio; choose on/off bitmaps. On forces normal image, off forces clicked image, independent of pointer palette. |
| TraceTracker::TraceDraw | 0x080dd950 | Opposed blue .4/.7 gradient, alpha .5, dynamic red/green highlight; centered Small text, .85 normal opacity and control clipping. |
| SvbCycle | 0x0817b060 | Tick only when accumulated selected CPU work exceeds one. A zero-priority tracker stops observing/beeping, while connection tracing remains independent. |

Tick reads accurate time separately when predicting, checking/rescheduling a
beep, throttling captions and recording their update. Prediction is wall time
plus nominal TimeRemaining*1000 when the active cursor changes. The previous
cursor survives inactive traces and interface recreation. Muting still advances
beep deadlines; unmuting does not force an immediate beep. The beep interval
uses a truncated integer millisecond difference divided by 20 with truncation,
not a rounded binary32 numerator. Past predictions can produce nonpositive
intervals; do not clamp their cadence. tracebleep.wav uses quarter gain.

Tick assembly at 0x080dd099–0x080dd0c6 truncates the difference, reloads the
integer with FILD and divides without an intervening binary32 store. Percentage
assembly at 0x080dd27f–0x080dd2b8 does store the numerator as binary32 before
division. The focused numeric check compares every nonterminal cursor for
route sizes 3..256 with those recovered binary80/binary32 operations.

Caption precedence is Traced, No Traces, Trace begun at cursor zero, then a
500-ms caption gate. Version 1 displays In progress until cursor >= size-2,
then Trace Imminent. Version 2 truncates 100*cursor/(size-1). Version 3 shows
nominal seconds; version 4 adds the nonnegative truncated wall-clock estimate.
No observer starts or advances a trace. Closing removes only its task; hiding
stops observation and beeps while preserving task timing/mute state.

## Standalone ownership

The [pack observation rule](../content/security.md#trace-tracker-observation-rule)
owns caption precedence, clock-read order, prediction and beep scheduling.
Read-only Tick reconfirmation used the exact program path and analyzed
revision `1792877132011:0c9fe5fc:47` with unsaved changes. The C++ task supplies
the scoped clock and accepted trace snapshot after world dispatch, then commits staged state,
caption and cue together. It does not consume game RNG or change the
connection or its counters. The [pack launch rule](../content/software.md#installed-software-launch-rule)
selects the observer after the live installed-file check.

The [pack view](../content/security.md#trace-tracker-view) declares the passive
display, gradient, buttons, entrance and cue. The shared task panel and canvas
interpolate movement, prepare glyphs, bitmaps and sound, and clip rendering. Destruction hides the
view. CPU-row Show recreates it with the native title and entrance movement,
retaining task timers and mute. Status templates live under trace-tracker.ui
with named integer percentage/seconds/estimate arguments. English uses native captions; localized
single lines are shaped whole and clipped to the native display rather than
shortened. Canonical task/file IDs and resource paths are untranslated.

The monotonic uint32 host clock is extended in C++ across rollover. Regressions
or gaps over INT32_MAX ms reject. The rule rejects predictions exceeding
signed-32 milliseconds instead of copying native integer overflow. For routes
with 2..256 hops, native percentage operands are exact binary32 integers and truncation
agrees with bounded integer division. These are transport/rendering decisions,
not new game timing rules. Native raster, audible and physical-input parity
remain separate acceptance gates.
