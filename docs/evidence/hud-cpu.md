# Passive CPU display

Historical acceptance record. Its command-line startup/tutorial overrides are
retired; current launches use saved startup preferences and in-game controls.

M11a2c adds the recovered title/scale as a prepared desktop component. Task
execution, utilization values and real desktop entry remain separate work.

## Running task rows

T3a3b1 extends HudCpu using fresh reads of the analyzed Linux reference
identified below. HUDInterface::Create calls SvbCreateInterface at (335,15).
SvbCreateColumn at `0x0817c3e0` registers a 100×10 mask and a zero-width bar at
`(335,23+15*i)` with the task title. Its arrow buttons are 10×10 at x=324 and
x=436. The mask is passive. SvbUpdateInterface at `0x0817b6d0` updates the row
count and requests a 500 ms width resize. The instructions at
`0x0817b765–0x0817b785` multiply the wrapper's binary64 priority by 100 in
extended precision and truncate toward zero. Svb_column_draw at `0x0817c7f0`
paints the allocated share and draws the title even at zero width.

Svb_increase_click and Svb_decrease_click at `0x0817c5e0` and `0x0817c670`
change and compensate priorities, then update the controls. The standalone
arrows publish a task handle and direction. Desktop validates the handle and
calls the existing selected Lua allocator through TaskRegistry. C++ owns the
row identities, rendering and resize. Each row keeps one resize from its
current width to the latest target. Shifted rows receive new control identities
so a retained intent or highlight cannot address another task.

Tutorial step 18 highlights `svb_priority_mask 0`. The existing semantic hint
resolves to that control. The task list and animation remain transient.
Row release and task view hide/show are the remaining T3a3b slice.

## Native and source evidence

Fresh manager status/instances/doctor and PID 9614 Uplink.rep handles identify
`/Users/alex/Uplink.gpr`. Exact MCP metadata and Program Information identify
`/Linux/uplink.bin.x86`, x86:LE:32:default, gcc, base 0x08048000, 6,710 analyzed
functions and imported SHA-256 matching the freshly hashed original executable:
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Reads use saved revision `1792877132011:770c9b27:3`, unsaved false. Doctor retains
only the known basename/exact-path mismatch; exact MCP calls succeed. No Ghidra
mutation or native runtime execution was performed.

| Fresh native function | Contract |
| --- | --- |
| HUDInterface::Create, 0x0806b010 | Call SvbCreateInterface with origin 335,15. |
| SvbCreateInterface, 0x0817b9f0 | Register svb_mask at origin-3,-4,106x11; svb_titlebar at origin.x,origin.y-15,100x12 with CPU usage; svb_scalebar at origin,100x5 with 0...........50...........100. Mouse callbacks are null. Task columns depend on actual registered tasks. |
| Svb_textbutton_draw, 0x0817ccd0 | Emit black vertices/glEnd without glBegin, then white GciDrawText with font 5 at x+2,y+1+h/2. No control scissor is installed. |
| Svb_button_draw, 0x0817c9b0 | Draw opposed-corner blue quad, normal low/high 0.4/0.7, then the same white small-font baseline. No border/scissor. Alternate pointer palettes exist but passive registrations do not activate them. |
| SvbUpdateInterface, 0x0817b6d0 | Create/remove/update real task columns; with none, do not fabricate a utilization value. |

Text-draw disassembly confirms vertices at 0x0817cd0b/20/38/4d, glEnd at
0x0817cd52 and GciDrawText at 0x0817cdab, without a glBegin call. Standalone
preserves the background behind the title, following the existing source adapter.
This does not establish full OpenGL/raster/font parity, including alpha state.

CPU title controls leave the background untouched and render white text
without control clipping. The gradient has no border. The standalone gradient
mechanism retains its copyright/license notice.

## Standalone mapping

[HudCpu](../../src/ui/hud_cpu.h) validates both catalog labels and all control IDs
before registering passive controls in the shared manager. Failed preparation
removes only owned registrations. Cancellation/destruction preserves replacement
and unrelated controls. HudCpuView borrows the same fonts, prepares a copied blue
gradient texture and uses existing legacy/shaped text renderers. The owner must
preflight its first unpresented frame, as for other HUD components.

Reference English retains native unclipped glyphs at baselines 7 and 18. Other
providers/locales shape complete UTF-8 lines at the same baselines, clip only
horizontally to the 100-pixel fields, and retain full vertical ink. This explicit
localized layout choice can clip long translations; it never shortens captions.
Labels are single lines, including empty strings. The caller's clip is restored.
The title/mask leave background pixels unchanged; only the scale paints its fixed
100x5 gradient, independent of theme and input state.

Base keys hud.cpu.title and hud.cpu.scale own visible text. Internal svb_* IDs are
not translated or shown as tooltips. There is no game rule, Lua target/host, session
reference or save schema. Base 0.26.0/runtime v26, gameplay fingerprint, API 1,
wire formats and pins remain unchanged. Catalog-only replacements use normal
contributions. See the [catalog guide](../script-boundary.md#accepted-ownership)
and [provenance](content-origins.json).

## Checks and limits

Synthetic SDL checks compare the white English masks at native baselines, unchanged
background outside the scale, unclipped scale glyphs, four fixed gradient samples,
no border, passive pointer behavior and caller clip restoration. Localized/empty/
multiline catalog contributions check full UTF-8 captions, horizontal clipping,
preparation rejection and stable gameplay identity. Duplicate IDs, cancellation,
replacement controls, pseudo-locale drawing and unchanged storage cover ownership.
The shared gradient extraction also runs existing UI regressions.

Exact builds, suites, installed-content/renderer and preceding-v26 restore checks
are recorded in [historical slice log](../STATUS.md#historical-checks). Public checks use authored fonts
and data, without retail assets/personal saves. CI adds the CPU harness against
installed content; remote jobs were not run. Task execution/utilization, map/Links,
real desktop entry and native runtime/raster/audio/gameplay parity remain pending
or unverified. The original checkout and captured source bytes remain unchanged.

## CPU lesson with Finance open

In Linux x86 revision `1792877132011:0c9fe5fc:47`,
`HUDInterface::FinanceClick` at `0x0806c2b0` opens local page 9 or closes
the local pane. Both paths reach `SvbShowAllTasks` through
`LocalInterface::RunScreen` at `0x08079ad0`. Finance does not remove the
CPU controls. In macOS x86-64 revision `1792887617858:aebc3458:3`, the
Tutorial callback at `0x100092160` also highlights `svb_priority_mask 0`.
The row builder at `0x1000b6460` creates a zero-width bar and two priority
arrows. The draw callback at `0x1000b6310` draws the name independently of
the width. The macOS executable SHA-256 is
`05d9fbee1da9aa4690354ceee20fc9c1d1df7a5103dab9568be6a7931994386c`.

Standalone Finance replaces only its local-pane controls. The Desktop
synchronizes the CPU rows independently from the live task list. If the
reported failure recurs, retain the full frame, active task list and Tutorial
window position to distinguish a missing row from an obscured one.

## Missing Tutorial row investigation, 2026-11-11

The reported chapter-one screenshot has no task row beneath CPU usage. Fresh
read-only SvbCreateColumn/SvbUpdateInterface/Svb_column_draw recovery confirms
the existing geometry and unconditional task-name drawing, even at zero width.
The native lesson refers to this task list.

The replay contract now checks final-frame pixels for both the white task name
and the blue allocation bar at 335,23,100x10. Earlier checks used the retired
replay override through two fresh Frontend instances. The retained contract checks direct launch, Gateway Yes, custom
Software launch and the actual CPU lesson with Finance open. Previously it
checked control registration and the hint halo without proving the row survived drawing.

The new checks pass with synthetic software rendering and with both retail
resource layouts on Intel macOS/Cocoa/Metal using installed base/examples. An
inspected pre-present CPU-lesson readback shows Tutorial and both priority arrows
beneath the meter. Set HE_TUTORIAL_CAPTURE to an existing directory when running
the replay driver to save optional BMP checkpoints outside the repository.

No production change was needed to obtain that frame. The supplied failure is
not reproduced; its cause remains unknown. This check does not prove the user's
exact launch/session, physical-window acceptance, listening, native raster
parity, Windows/Linux execution or the rest of T5b. The plans remain open.

T12a3c regression verification exposed a missing-name-or-bar assertion during a
parallel run; its isolated replay passed. Frontend adds actual preparation time
to its entry clock, but the restored replay check used a fixed update at 600 ms.
The check now advances beyond that measured entry plus the native 500-ms bar
resize. Failure diagnostics identify the checkpoint, name/bar pixel counts and
registered bar width, and optional captures are saved before the assertion.
This corrects a test clock assumption. It does not establish the cause of the
user's missing row or change CPU rendering in production; T5b remains open.

T13c1 also checks the reported CPU/Finance lesson with Software left closed.
The full four-case software-renderer run and focused default sanitizer/installed
retail checks pass; the inspected Metal frame shows Tutorial below the meter.
Other cases preserve the open-menu comparison. No CPU production code changes.
A fresh exact-path desktop attachment timed out, and bundle-ID selection was
ambiguous across four build/install copies. The app remained running, but no
interactive game state was observed. See [the acceptance audit](../STATUS.md).
The original missing-row report and physical/listening gate remain open.

## Tutorial task caption localization, 2026-11-13

L4b4b starts from 4705ea5. Fresh read-only manager/MCP checks identify the same
Uplink project, exact program, analyzed state and on-disk/imported SHA-256 listed
above. The saved revision is still 1792877132011:770c9b27:3, unsaved false.
Doctor retains its known basename/path mismatch; exact-path reads succeed.

TaskManager::RunSoftware 0x080dbd50 compares the canonical name Tutorial, constructs
Tutorial, sets its version and passes the original name into SvbRegisterTask.
SvbRegisterTask 0x0817bd00 stores that name in the wrapper before publishing CPU
controls. SvbCreateColumn 0x0817c3e0 copies the wrapper name into the row caption.
These reads establish the default spelling and identity/display coupling, not
a native localization API. No native execution or Ghidra mutation is performed.

HudCpu now maps the canonical Tutorial name to the plain single-line catalog ID
org.hackerelite.base:tutorial.ui.task.title, using the same path as the other
implemented tasks. English retains Tutorial; en-xa uses authored bracketed text.
Catalog contributors can replace the display caption without changing the task
record, handle, Lua observations, priority actions or saved state. C++ owns this
mapping; no Lua behavior, host or schema is added. Native unclipped row drawing
is retained, so long translations can overlap adjacent controls.

The [provenance](content-origins.json)
separates native wording from the localization extension. Base 0.124.0/runtime
v123, gameplay digest, eighteen providers, numeric patches and body 9 stay fixed.
Focused default/custom, invalid-caption rollback and real pseudo-locale replay
checks are recorded in [historical slice log](../STATUS.md#historical-checks). The earlier missing-row
report and full platform/input/listening acceptance remain open.

The installed Linux/X11 application also reopens a previous body-9 agent with
the new en-xa caption and a private catalog-only Guide replacement. Both historical
replay launches created the view/row and exited zero with empty logs. Raw
window crops distinguish the old name mask, new pseudo caption and custom caption;
read-only probes retain twelve canonical saved-fact groups. Base/default/custom
gameplay digests still match. This checks the presentation extension, not a
custom gameplay rule or the user's original missing-row failure.
