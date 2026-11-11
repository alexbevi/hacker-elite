# Tutorial replay and daemon

T3b1, 2026-11-10. The observable result is `./hacker-elite --run-tutorial`
starting one fresh visible tutorial after agent login or boot. The flag is an
authored extension. It does not mean the native executable has this option.

## Reference and recovery

Read-only Ghidra project `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base `0x08048000`, 6710 functions.
Fresh metadata and Program Information confirm the imported executable path,
analyzed state and imported SHA-256. Its on-disk hash independently matches
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Manager reports Ghidra 12.2/MCP 7.0; its existing doctor path/basename mismatch
remains separate from the successful exact-path MCP reads. No binary annotation,
Ghidra mutation or native execution was performed.

| Native function | Address | Recovered contract |
| --- | --- | --- |
| Tutorial::CreateInterface | 0x080e2850 | Five controls; initial lesson 1.1. Title 200,400,235,13; Skip 435,400,40,13; Close 475,400,13,13; text 200,413,288,50; Next 447,447,40,15. |
| Tutorial::NextClick / NextDraw | 0x080e2e80 / 0x080e3080 | Only allowed Next latches; disallowed Next does not draw. No caption-complete gate. |
| Tutorial::NextMouseDown / NextMouseMove | 0x080e2f00 / 0x080e2f80 | Press/hover feedback requires allowed Next. |
| Tutorial::TitleClick / MoveTo | 0x080e3130 / 0x080e2490 | Select the task and follow pointer; MoveTo raises owned controls and uses offsets 1,1; 236,1; 276,1; 1,13; 247,47. |
| mouse / Game::IsRunning | 0x08051640 / 0x0805a590 | Right release clears task selection only with positive game speed. |
| Tutorial::CloseClick | 0x080e31d0 | Remove the task. |
| Tutorial::RunMenu / CreateMenuInterface | 0x080dfc50 / 0x080df670 | Clear lesson/Next, show three chapter buttons and their descriptions; use recovered menu strings. |
| Tutorial::MoveMenuTo | 0x080e2040 | Menu offsets 10,15/31/47 and 90,15/31/47. |
| Tutorial::RemoveInterface / ShowInterface | 0x080df3a0 / 0x080deda0 | Remove controls/menu or raise surviving controls. |
| Tutorial::MainTextDraw / text_draw | 0x080e2cb0 / 0x08054f10 | Opposed-corner RGB 8,20,0 / 8,20,124 gradient, RGB 81,138,215 border, clipped small text at x+10/y+10 with 15-pixel line spacing. |
| Tutorial::RunTutorial1 | 0x080e14f0 | Chapter-one captions and their presentation durations. |

[The task recovery](tutorial-task-lifecycle.md) establishes Script43's direct
launch without installed-file admission, TaskManager's shared CPU cadence and
raw mouse input x+3/y. [The full ledger](tutorial-transitions.md) records Next,
Skip/menu transitions and every chapter-one duration. These remain independent
from the new CLI extension. Default durations are 3000 ms; memory/status/finance
open use 1000 ms, and finance balance/location/map/mail-open use 2000 ms.

The [source revision record](../source-revisions/2026-11-10-tutorial-replay.json)
compares four relevant source files at clean HEAD
`46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e`. No implementation is imported. The
original checkout's Git state and all 153 captured file hashes remain unchanged.
The native UI strings and hashes are in
[pack provenance](../../packs/org.hackerelite.base/provenance/tutorial-daemon.json).

## Standalone mapping

- Frontend retains a one-shot request through login and unfinished boot. After
  checked Desktop publication, it consumes the request and calls
  Desktop::runTutorial. A new process with the flag creates a new task; closing
  it does not trigger another launch. No profile/session rewrite or saved flag.
- GameSession::startTutorial follows direct Script43 admission and activates the
  selected `org.hackerelite.base:tutorial.progression`. The existing selected
  `tasks.cpu-policy` remains the only source of cadence/allocation/work rules.
- Desktop supplies current Hardware/Memory/Status/Finance/Mail/other-or-none and
  hidden/compact/expanded map observations. Actual first mail/mission references
  still come from GameSession. Mission-pane observation awaits T4.
- Frontend injects SDL_GetTicks through TaskClock. Desktop applies pending input
  before shared dispatch and synchronizes the view afterward. TutorialDaemon
  never sends Tick. Pause prevents task progress and pointer following;
  presentation reveal uses its separate wall clock.
- TutorialDaemon owns weak control callbacks, reveal and chapter-menu state.
  Next sends Continue, Skip sends Skip and chapter one sends SelectDesktop.
  Lua chooses the resulting lesson/menu outcome. Chapters two/three show an
  explicit authored unavailable notice and never report rule completion.
- Close removes the task. Session revision, registry activity and handle identity
  guard callbacks. Error retirement removes controls/cancels reveal; Desktop
  removes the failed task when the selected CPU registry permits it and reports
  failure. There is no default-provider fallback or automatic retry. UI
  preparation plus task creation is not a general launch rollback transaction.
- Selected views are drawn/hit-tested above other panes; modal dialogs remain
  above the daemon. Title click selects/follows, positive-speed right release
  deselects. ButtonManager retains logical coordinates over blank canvas while
  clearing hover/tooltip there; outside-viewport/window-leave still clears the
  pointer. This fixes a shared mechanism needed for native raw-pointer movement.

## Text and compatibility

Eighteen `org.hackerelite.base:tutorial.ui.*` keys preserve native title, controls,
menu descriptions and tooltips. `tutorial.ui.unavailable` is authored feedback.
No resource path or button ID depends on translated text. Catalog-only changes
leave the base 0.97.0/runtime v97 gameplay identity and all eight providers fixed.
No new host, export, feature, state schema, script bytes or save fields.

Reference English uses native geometry and legacy metrics. Localized/shaped
narratives preflight the complete target and may grow the body from 50 to 200
pixels, moving Next to its bottom. Larger text rejects with error feedback.
Controls retain single-line text and clip expansion. Reveal uses whole Unicode
graphemes. Panel growth is an engine localization adapter, not native behavior.
The synthetic en-xa welcome exercises this growth; it does not establish fit for
all fonts, scripts or every lesson. Native hints are not implemented in this slice.

## Checks and limits

`tutorial-replay-contract` uses synthetic resources, temporary UTF-8 profile
paths and actual Frontend/Desktop/GameSession owners. It checks restored-agent
replay across two fresh Frontend instances, no-flag
behavior, deferred post-boot replay, one-shot Close, unchanged stored bytes and
mtimes, real Lua/CPU dispatch, one-transition Next, disabled feedback, actual
Hardware/Finance observations, menu restart, unsupported chapters, dragging,
right-release selection, cleanup on missing art and localized panel growth.
The installed tutorial and CPU example packs replace their respective defaults
through the same APIs. Headless progression and registry contracts remain
separate checks of the complete chapter-one rule and task lifetime.

The progress entry records exact build/install/regression commands and results.
The current result is bounded to Intel macOS/AppleClang with dummy/software SDL
and synthetic art. No physical input, listening, retail screenshot/native-process
comparison, Windows/MSVC, Linux/GCC, Apple Silicon or hosted job was run here.
At this checkpoint CPU columns, view recreation, owned hints, ordinary launch,
mission details and later chapter mechanics were still open. The complete
chapter-1 walkthrough and L3 durable recurring-rule/save/restart acceptance
require separate checks.

The subsequent [movement slice](task-window-movement.md) retains this native
pickup mode and adds held title dragging with captured release. It also records
which native task windows opt into movement and why MessageBox remains fixed.
The [Gateway launch](cpp-desktop-navigation.md#gateway-tutorial-launch) uses the
same direct admission and presentation as replay before it opens Links.
