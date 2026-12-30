# Movable task windows

2026-11-10. Repositioning is C++ UI behavior. Tutorial supports native title-click
pickup/right-release drop and an added held title-drag gesture. Message boxes
keep their native fixed layout and title-to-dismiss action.

## Native evidence

Fresh exact-path reads from project `/Users/alex/Uplink.gpr`, program
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base `0x08048000`, 6710 functions.
Program Information confirms analyzed=true and imported SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Manager identifies Ghidra 12.2/MCP 7.0, PID 9614/port 8089. The manager reports
the program basename, and MCP project info confirms the exact open path. The
native evidence comes from read-only decompilation.

| Function | Address | Contract |
| --- | --- | --- |
| Tutorial::TitleClick | 0x080e3130 | Resolve the task PID, set follow flag and select it through TaskManager::SetTargetProgram. |
| Tutorial::MoveTo | 0x080e2490 | Move the five controls together, raise them and move any chapter menu. See the original offsets in [replay evidence](tutorial-replay.md). |
| TaskManager::Update | 0x080dbbf0 | Move the selected following task to mouse x+3/y with zero animation duration after the optional shared CPU cycle. |
| mouse | 0x08051640 | Left release dispatches at its current hit. Right release deselects the task at positive game speed. |
| UplinkAgentList::TitleClick | 0x080e4b20 | Sets follow flag and selects its task, as Tutorial does. |
| VoiceAnalyser::TitleClick | 0x080e7970 | Sets follow flag and selects its task, as Tutorial does. |
| UplinkTask::MoveTo | 0x080e52b0 | Empty base implementation. Movement is an opt-in task-view responsibility. |
| create_msgbox / create_yesnomsgbox | 0x08052570 / 0x08052280 | Register fixed panel geometry and a full-screen blocking control. Title release invokes closeclick_msgbox. |

[The prior task recovery](tutorial-task-lifecycle.md) establishes positive-speed
Game::Update gating, task identity, teardown and target lifetime. The sampled
other task classes establish the shared interaction pattern.

## C++ mapping and held-drag extension

[TaskWindowMovement](../../src/ui/task_window_movement.h) owns only gesture
state and computes a requested origin. TutorialDaemon validates the session
revision, registry and task handle, then moves the controls and shaped text.
[PanelMotion](../../src/ui/panel_motion.h) samples movement for Bypass, file
tools, Voice Analyser, Decypher and LAN progress. Its callers keep their
existing rounding, duration, target and reload semantics. Decypher declares
its pickup offset through the [pointer-follow policy](../content/software.md#decypher-task-and-current-page-publication).

Native click pickup retains x+3/y and recovered MoveTo offsets, including chapter
controls. The [bundled pointer policy](../content/runtime.md#desktop-pointer-release-policy)
deselects on right release while retaining the follow flag.
Positive game speed gates movement.

Held drag is an authored UX extension. Title press records the current grab
point. Logical motion with the left button held selects the task and translates
its current geometry while preserving the grab point and control spacing.
Release drops the window at the final valid logical position, including when
it lands outside the title. Focus loss, pause, modal blocking or unpressed
motion ends the gesture. Normal release-position dispatch then resumes.

The [desktop pointer policy](../content/runtime.md#desktop-pointer-release-policy)
routes motion and left release to the live capture owner from title press
until drop. `ButtonManager::event` with `PointerRouting::TrackOnly` performs the usual logical
coordinate/window validation and pressed-state release without invoking a hit
callback. This prevents dropping over Next, Skip, Close, a chapter or a sibling
control from activating it. A click without motion still performs native pickup
if released over the title. Capture checks the SDL window ID.

Only Tutorial currently opts in. Standard MessageBox remains fixed and its title
still dismisses it. Later task views can reuse the gesture mechanism after their
own native movement and ownership contracts are recovered. Gesture state lives
with the C++ view and expires with it.

## Verification boundary

The replay contract uses synthetic art and actual SDL/Frontend/Desktop/session
owners. Added checks exercise default/custom providers, all chapter-menu controls,
shaped en-xa text in a resized window, preserved grab offset, final-release
coordinates, release over chapter controls without activating them, foreign
windows, focus loss and pause. Existing native pickup/right-drop and selected
Lua progression checks remain in the same contract. Shared input, message-box
and Desktop checks are recorded with exact commands in [historical slice log](../STATUS.md#historical-checks).

The replay check uses synthetic SDL events and art on Intel macOS. It ran with
both dummy and Cocoa video.
