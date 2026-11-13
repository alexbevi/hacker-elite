# Installed localized onboarding and chapter one

## Checkpoint, 2026-11-13

The installed Linux application completes onboarding and tutorial chapter one
with both supported retail resource layouts. Each agent then survives a fresh
process/login, and a third process exercises the actual --run-tutorial option.
This is generated X11 input through the application event loop, not physical
input or execution of a retail executable.

Runtime source is 0101351, with the unchanged base 0.124.0/runtime v123/body 9.
Later documentation commits do not alter that runtime. The executable SHA-256 is
694249ce1e72107dae9216372084215dd8b3e1d04380ddef0f0dd7f916e00c7d.
The [platform record](current-platforms.md) establishes the build, full suites
and separate installation. No diagnostic executable is used for these journeys.

## Environment and launch

All runs use the separate he-m14b2-comparison runtime container, from /tmp as
the unprivileged ubuntu user. Xvfb :105 provides 1024x768x24; SDL uses X11,
software rendering and dummy audio. Locale en-xa, --localized and explicit
DejaVuSans.ttf exercise shaped text. No font is bundled with the game.

| Resource layout | World map | Agent directory |
| --- | --- | --- |
| windows-linux | defcon | /home/ubuntu/l4-linux-shm-control |
| macos | original | /home/ubuntu/l4-macos-enxa |

The second row describes macOS **assets on Linux**, not macOS OS execution.
Retail copies match the guarded original archives. Agents and captures are
disposable private inputs outside Git. The first windows-linux process explicitly
sets SDL_FRAMEBUFFER_ACCELERATION=0 during the preceding display comparison;
subsequent processes and the macos-layout journey use the default hint.

For each table row, the launch has this form:

```sh
DISPLAY=:105 SDL_VIDEO_DRIVER=x11 SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy \
  /opt/hacker-elite-current/bin/hacker-elite --login VARIANT RETAIL_DIRECTORY \
  /opt/hacker-elite-current/share/hacker-elite/icu/icudt79l.dat \
  /opt/hacker-elite-current/share/hacker-elite/packs/org.hackerelite.base \
  --startup login --locale en-xa --localized \
  --fallback /usr/share/fonts/truetype/dejavu/DejaVuSans.ttf --world-map MAP \
  --profiles AGENT_DIRECTORY/active --retired-profiles AGENT_DIRECTORY/retired \
  --preferences AGENT_DIRECTORY/settings
```

The third launch appends --run-tutorial. It reuses the saved agent and logs in
through the roster/password/Proceed controls. F12 exits each process successfully.
All six application stdout/stderr logs are empty. No source tree is mounted in
the runtime container.

## Observed journey

New User, initial loading, About, public menu, membership and registration lead
to London gateway selection, explanation, connection and boot. The boot OK and
Gateway Yes controls enter the real Tutorial through the default selected rule.
No test hook advances its clock, lesson cursor or game state.

Chapter one reaches Hardware, Memory, Status and Finance; the running-program
lesson; expanded map and its separate Close; the first mail; mission details and
Close; and the chapter menu. Software remains closed at the CPU lesson, matching
the supplied report. On both layouts, saved window pixels at 335,23,100,10 contain
78 bright task-name pixels and 922 blue allocation pixels. Captures show the two
priority controls as well. Both final chapter-menu RGB crops match exactly at
200,400,288,63. This is stronger than a control-registration check, but does not
reproduce or explain the original missing-row screenshot.

The first process saves and exits. A fresh second process selects the roster
entry, accepts its password and reaches the restored Gateway and Finance pane.
Read-only installed session-storage-probe --load results before and after that
opening match exactly for agent, gateway, gateway index, account, ratings, hosts,
links, messages, missions, interest deadline, RNG state and boot completion.
The inspected generation remains 6 for windows-linux and 4 for macos. Advancing
wall/game time is not compared as an immutable fact.

The restored second-process window has no task-row pixels, preserving native
transient task lifetime. The third process with --run-tutorial creates the real
Tutorial view and restores the same 78 name/922 allocation pixels in both layouts.
It does not rely on a retained view from the preceding process.

## Localization and remaining work

Expanded pseudo text appears in login/registration, gateway pages, daemon text,
Finance, map controls, mail, mission details and the chapter menu. The daemon
changes height for longer lessons; generated Next clicks follow its actual
captured panel border. The registration pixel audit in the platform record
disproves the earlier disappearing-text diagnosis. Do not change the renderer
on that evidence.

This journey does not measure every catalog entry or certify every field's fit.
At this checkpoint en-xa falls back for 179 of 1,128 English entries.
The CPU row also exposes a concrete ownership gap: Tutorial uses its canonical
task name directly, unlike the catalog-backed File Copier, Password Breaker and
Trace Tracker captions. Queue a C++ display/catalog fix while preserving task
identity, Lua observations, save state and default English spelling.
L4b4b subsequently closes that caption gap through the existing catalog path;
see [the implementation](hud-cpu.md#tutorial-task-caption-localization-2026-11-13).

L4b/M14b5 remains open for wider current Desktop/custom-catalog checks
and their localization limits. Chapters two/three retain their automated proofs;
this installed journey completes only chapter one. T13c/T5b physical input,
listening/intro stutter and the unexplained original missing-row report remain
open. Windows/MSVC, hosted CI, Apple Silicon and native raster parity are not
established here. Keep both plans and their progress records.
