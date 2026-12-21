# Development status

The [capability audit](../AUDIT.md) tracks game coverage and permanent exclusions.
Original Uplink save import and IRC are outside the project scope.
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

Start acceptance work with the Cocoa walkthrough. Obtain physical-input and
listening observations separately. During development, run only local macOS
checks under the [verification policy](../ARCHITECTURE.md#development-verification)
and [test-selection policy](TESTING.md).

## Maintenance

The [C++ refactoring plan](REFACTORING_PLAN.md) lists the next ownership and
readability changes and the behavior each must preserve.

## Further game development

- Follow the [mission plan](MISSIONS_PLAN.md) for campaign, LAN, mission
  generation and scheduler acceptance. The [tracing plan](TRACING_PLAN.md)
  covers investigations and access logs.
- Use the [mission authoring guide](content/mission-authoring.md) to build,
  validate, translate and reopen a contributed file job.
- Deferred standalone enhancement: let players close additional bank accounts.
  Both inspected retail builds leave accounts intact. See
  [native account closure](evidence/financial-missions.md#bank-account-closure).
- See [AUDIT](../AUDIT.md) for remaining news, story, service, tool and ending
  coverage. Release signing, notarization, installers and online pack
  distribution are separate delivery work.

## Historical checks

Use Git for completed work and its validation limits. The former migration log
is available with `git show 1c37442:PROGRESS.md`. The installed Linux journeys
(onboarding, tutorial chapters, Desktop and custom gameplay) and Linux/Intel
macOS install audit are in `docs/evidence/installed-*` at `abf1a702`. The journeys
used generated input and apply to their recorded binaries and assets. The
physical-input and audible checks above remain open. Copied-code and dependency
attribution is in [NOTICE](../NOTICE).
