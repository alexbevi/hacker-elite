# Gateway boot

## Native evidence

Read-only manager status/instances/doctor, PID 9614's Uplink.rep handles, exact
project metadata and Program Information identify `/Users/alex/Uplink.gpr`,
program `/Linux/uplink.bin.x86`, x86:LE:32:default, gcc, base 0x08048000, analyzed
and 6710 functions. Imported and freshly hashed disk SHA-256 are
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Revision `1792877132011:770c9b27:3` is saved with no unsaved changes. Doctor still
reports its known basename/exact-path mismatch; exact MCP queries succeed.
No Ghidra mutation or native runtime execution was performed.

Fresh decompilation establishes these reachable steps:

| Function | Recovered contract |
| --- | --- |
| ScriptLibrary::Script36, 0x08060500 | Remove connection widgets; disconnect/reset, select blank remote page 5, schedule Script40 after 100 ms. Disconnection/home-route ownership was recovered in M9c1. |
| ScriptLibrary::Script40, 0x0805ff50 | First call creates title, empty percent caption with 0 % tooltip, one-space package caption and 0x15 bar at 190,210; resize to 200x15 over 5000 ms. Later calls sample width, format percent, select one of eighteen package bands and schedule another 100-ms sample. At 100%, retain the previous package and schedule Script41 after 500 ms. |
| ScriptLibrary::Script41, 0x0805f470 | First row removes download controls. Fourteen 400x15 rows appear at 20,130+20*i. Each later row adds [OK] at 450,130+20*(i-1) for its predecessor. Each row requests done.wav and another callback after 250 ms. The callback after row 13 only schedules Script42 for another 250 ms. There is no OK_13. |
| ScriptLibrary::Script42, 0x0805fd80 | Remove check/OK rows, ensure local interface visibility, set game_firsttime=0 and select remote page 6. Native code has no standalone session record or save-error UI here. |
| GciTimerFunc/GciMainLoop, 0x08176570/0x08176200 | Schedule relative to current SDL ticks; dispatch only when deadline < now, before idle. |
| EclRegisterResize/Animation, 0x08178810/0x08178450 | Snapshot current size/origin and store float32 size velocities; unchanged origin, millisecond duration. |
| EclUpdateAllAnimations, 0x08178a20 | Apply truncated elapsed-time displacement before completion, snap to target at completion. Animation updates follow timers through idle. |

Script40 disassembly at 0x0805ff83..0x0805ffad confirms width*100/200 with an x87
control-word change at 0x0805ff9e and FISTP at 0x0805ffa7 for truncation. Width/2 is equivalent for this 0..200 integer
bar. The global-communications band is 60..74%; the late-frame test intentionally
jumps from the first sample to 100% and keeps that earlier package caption.
Original capitalization and spelling are preserved, including the literal hardware
claims, Kernel Initilisation and Task-Manager you can read fast. They do not read
or change actual session hardware.

## Standalone mapping

The [boot view](../../packs/hacker-elite/src/ui/screens/gateway_boot.lua)
chooses the controls, delays, package bands, check order, acknowledgements
and [sounds](gateway-sounds.md). The English `boot.*` messages preserve
the [native strings](../../tests/fixtures/gateway-boot-strings.json).
The percent message takes a named integer.

The [sequence host](../content/runtime.md#connection-sequences) validates
the initial layout while hidden. The [panel](../../src/ui/sequence_panel.cpp)
starts resizing on first display. The timer sees the previous integer width
before the host advances it using a binary32 rate and truncated displacement.
A rejected step stops the timer and resize, retains the preceding frame and
keeps Return available.

The view requests completion once. [Frontend](session-startup.md) retains
the rows until the desktop is prepared and the session save succeeds.
Only the completion flag persists. An unfinished session restarts boot and
a completed restore bypasses it. The view has no session or filesystem access.

## Checks

[Lua cases](../../tests/lua/ui/screens/gateway_boot_test.lua) check package
boundaries and row, cue and delay order. The [SDL contract](../../tests/gateway_boot.cpp)
checks strict and wrapping deadlines, rebasing, rendering, translated messages,
late samples, replacement views, rollback and cancellation.
[Frontend checks](../../tests/gateway_sounds.cpp) cover first publication,
retry and completed restore. Synthetic fixtures cannot establish retail
rendering or audible output.
