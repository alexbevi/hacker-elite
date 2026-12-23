# Development status

The [capability audit](../AUDIT.md) tracks game coverage and permanent exclusions.
The [runtime inventory](runtime-inventory.md) points to code and checks.

## Open acceptance and reported defects

| Item | What remains |
| --- | --- |
| Login latency | Measure interactive restore on a played save. Use the [session benchmark](TESTING.md#played-save-benchmark) to isolate restore and publication time. |
| Click latency | Measure input-to-display delay for mail, Contact, market switches and file tools. Compare slow input, update, draw and present phases. |
| Session ownership | Views beyond the HUD and file tools still read the live session on the SDL thread. Connected ticks and tasks also run there. Only disconnected Very Fast due ticks with bundled rules use the serial worker. |
| Very Fast latency | Measure interactive speed during due events and reproduce the paused draw/present delays. [Clock mapping](evidence/session-clock.md#very-fast-dispatch). |
| Installed Cocoa walkthrough | Check default/custom views, focus, movement, cleanup and restore. Generated pointer coordinates missed controls; resolve delivery or use physical input. [Record](evidence/cocoa-input-readiness.md). |
| Physical input and IME | Physical typing, composition/cancellation, candidate selection and CJK remain unverified. Generated input is not physical-input evidence. [Delivery checks](evidence/cocoa-input-readiness.md#composition-event-delivery-2026-11-13). |
| Tutorial CPU row | Reproduce the reported missing row at the CPU/Finance lesson. Synthetic and Metal checks show the row. Capture the failing frame, active task list and Tutorial window position. [Checks](evidence/hud-cpu.md#cpu-lesson-with-finance-open). |
| Intro stutter and audible output | Listen on a real device for intro/music continuity and tutorial/UI cues. Decoder/refill and dummy-audio checks do not resolve the report. [Mechanism](evidence/audio-output.md). |

Start with the Cocoa walkthrough. Record physical-input and listening checks
separately. Follow the [test-selection policy](TESTING.md).

## Further game development

- [Lua game plan](ENGINE_PLAN.md) covers the engine boundary and development
  loop. Next, move the [cypher child](../src/app/high_security_page.cpp) to
  a pack view. Keep the grid and its [Decypher proof](content/software.md#decypher-task-and-current-page-publication)
  native. Check F5 during active work, child return and the separate Uplink
  administrator route without resetting the grid or granting access early.
- Follow the [mission plan](MISSIONS_PLAN.md) for campaign, LAN, mission
  generation and scheduler acceptance. The [tracing plan](TRACING_PLAN.md)
  covers investigations and access logs.
- Use the [mission authoring guide](content/mission-authoring.md) to build,
  validate, translate and reopen a contributed file job.
- Deferred standalone enhancement: let players close additional bank accounts.
  Both inspected retail builds leave accounts intact. See
  [native account closure](evidence/financial-missions.md#bank-account-closure).
- Delivery work includes release signing, notarization, installers and online pack
  distribution.

## Historical checks

Use Git for completed work and its validation limits. The former migration log
is available with `git show 1c37442:PROGRESS.md`. The installed Linux journeys
(onboarding, tutorial chapters, Desktop and custom gameplay) and Linux/Intel
macOS install audit are in `docs/evidence/installed-*` at `abf1a702`. The journeys
used generated input and apply to their recorded binaries and assets. The
physical-input and audible checks above remain open. Copied-code and dependency
attribution is in [NOTICE](../NOTICE).
