# M10d2 frontend music lifetime

Live --login now owns one AudioOutput and one selected MenuMusic for its entire
Frontend lifetime. The asset-free shell and static previews do not construct
these owners. They still run without an audio backend. No effect requests or
saved audio preferences are added.

## Native and source contract

Read-only checks on 2026-11-04 verified the responding Uplink project and exact
/Linux/uplink.bin.x86 program, x86:LE:32:default, gcc, base 0x08048000, 6,710
functions, analyzed and idle. PID 9614 holds /Users/alex/Uplink.rep files. Imported
and fresh disk SHA-256 are
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Manager status/instances and doctor were checked. Doctor still compares the
qualified program path against the basename and reports that mismatch; live MCP
project/metadata/options/analysis calls establish the actual identity. Decompiles
report saved revision 1792877132011:770c9b27:3 with no unsaved changes.

- LoginInterface::Create 0x080eb6f0 and FirstTimeLoadingInterface::Create
  0x080e90f0 return when already visible. Otherwise, sound_musicenabled == 1
  requests SgPlaylist_Play("main") before registering controls.
- Run_MainMenu 0x080fda70 selects first-time loading or login from version/first-time
  state. The already recovered main provider preserves same-playlist requests;
  a screen replacement does not create another music decoder.
- setcallbacks 0x08050bf0 registers idle through GciIdleFunc 0x08175c20.
  GciMainLoop 0x08176200 draws, polls queued events, stops when finished, then
  dispatches due timers and idle. idle 0x08050d10 returns if App::Closed; otherwise
  it updates animations, calls SgUpdate and invokes the app update virtual.
  Music is outside the game-speed clock gate.

[The source record](../source-revisions/2026-11-04-frontend-music.json) inspects
uplink.cpp, main_menu.cpp and the two Create methods at clean source HEAD
46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. Source main requests include New User and
Load. The engine services startup after controller creation and before the first
draw, then after caption animations on each loop. One audio owner survives menu,
onboarding, boot, Desktop and logoff. A music-load error ends the engine run.
No source tests or native executable were run in this slice.

## Standalone integration

Frontend declares AudioOutput before MenuMusic, so the selected rule is destroyed
before its device. Both outlive individual screens. Shared content/resources and
SDL video/window/renderer outlive Frontend. Constructor completion services the
initial selected request and prepares its stream before resuming playback and
allowing the application's first draw. A failed constructor unwinds the device
and VM; there is no default fallback or success-with-silence path after failure.

Login/loading entry and accepted Load navigation set one pending request. The
next service pass coalesces requests, matching source pending intent. After
screen updates it pumps AudioOutput and the selected MenuMusic before autosave
and preference service. The existing session-clock/UI update order is retained;
this does not claim exact native animation/music/world interleaving. Menu music
uses real device/control-thread progress and does not use session date, speed or
RNG. Paused sessions and modal screens still pump. Screen changes retain the same
owner and default track.

waitTimeout returns 16 ms while the selected music instance is active, including
a silent custom provider. This lets custom rules observe completion and requests
without input events and keeps queues refilled. The value is a wake target, not
a latency or underrun guarantee. Official SDL documents
[main-thread timed waits](https://wiki.libsdl.org/SDL3/SDL_WaitEventTimeout) and
warns that scheduling can exceed the requested timeout. Playback begins through
[checked logical-device resume](https://wiki.libsdl.org/SDL3/SDL_ResumeAudioDevice).
No VM, decoding or resource operation runs on the audio callback thread.

Accepted close first publishes any required session save, then cancels music.
Rejected save/close leaves audio running with the retained UI. Further updates
after accepted close return immediately. Runtime music errors propagate out to
the application boundary, which reports the sanitized provider/execution error
and unwinds Frontend. This follows source fatal music error handling; UI retry
and saved mute/volume options remain later work.

The same org.hackerelite.base:menu.music selection and menu-music-v1 contract
serve the live frontend and probe. No new exports, grants, catalogs, pack bytes,
runtime contract or save identity are introduced. Base 0.32.0/runtime v32 and
resolved base gameplay SHA-256
`5cc061758c16c4b3301404f4d413a13bdd7d67be92a9fefc2160103a4b381fce`
remain fixed. [M10d1 evidence](menu-music.md) defines rule and command validation.

## Verification scope

The [driver](../../tests/frontend_music.py) authors module bytes and frontend
artwork. Its [contract](../../tests/frontend_music.cpp) checks selected setup
before drawing, idle timed wakes, fresh postmix PCM after the first finite pass,
New User/Return retention, custom/silent replacement, initialization/runtime
failure, immediate close and final subsystem release. It drives the installed
live application through base/custom/silent startup and sanitized failures. An
invalid audio backend fails live startup but leaves the asset-free shell and
static preview usable. Existing paused autosave tests now expect the earlier
audio wake while still checking save deadlines and unchanged state.

CTest uses dummy audio throughout, including pre-existing frontend contracts;
shared login fixtures now include an authored bluevalley UN05. CI includes the
installed driver, but configured jobs are not evidence of another OS passing.
[historical slice log](../STATUS.md#historical-checks) records exact build/test/install results. Physical
playback/listening, native loop seams, hotplug, scheduling under sustained stalls
and other-platform execution remain unverified. Effects and persisted audio
settings remain subsequent M10 slices.
