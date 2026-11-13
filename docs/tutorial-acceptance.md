# Tutorial acceptance

The [local-only development decision](../ARCHITECTURE.md#development-verification)
supersedes earlier cross-platform gates. Native macOS validation is sufficient
during development. Windows/Linux, other architectures and hosted CI are deferred
unless explicitly requested and do not block tutorial/migration acceptance or
plan retirement. Earlier host/CI requests are withdrawn.

## Checkpoint, 2026-11-13

All three tutorial chapters and their required supported mechanics are
implemented. L4b4a through L4b4f now check installed localized onboarding,
Desktop, the actual hack, the Internal Services tour and a custom mission
reward on Linux. T13c/T5b and L4/M14 remain open for the evidence below.
Runtime code is 0559bcc, base 0.124.0/runtime v123/body 9. Full synthetic suites
passed on Linux/GCC and Intel macOS at 0101351; focused caption checks passed on
both at 0559bcc. These are separate from the installed event-loop journeys.
Exact checks and historical checkpoints remain in [progress](../PROGRESS.md).

| Required contract | Evidence | Remaining proof |
| --- | --- | --- |
| Native entry, chapters, strings, predicates and timing | [Native ledger](evidence/tutorial-transitions.md), chapter-two/three evidence and pack provenance; tutorial-progression and tutorial-replay. | Native runtime/raster comparison is unverified. |
| Real test hack and mission result | [Installed chapter two](evidence/installed-second-tutorial.md) uses actual purchases, direct caught failure, relay route, cracking/Proceed, copy/Memory placement, attachment/Send and deferred result with both retail layouts on Linux. | Physical/listening acceptance remains; general tools, later missions and mutable logs are outside scope. |
| Third chapter uses real pages | [Installed chapter three](evidence/installed-third-tutorial.md) visits the authenticated empty board, Help and gateway catalogue on both layouts. A child category fails the exact Help-root gate. | Physical walkthrough remains; mission generation/acceptance and gateway exchange are outside scope. |
| Custom instruction objective/text | Public Finance replacement, checked independently by tutorial-progression/replay. | Physical custom walkthrough/listening remains open. |
| Custom gameplay consequence | [Installed training-mail replacement](evidence/installed-custom-gameplay.md): the real file submission pays 25 credits and changes score/rank/mail. Finance, Status and MailReader retain results across a fresh launch. | This Linux/windows-linux case is separate from the completed [recurring L3 proof](evidence/recurring-interest.md). Physical custom walkthrough/listening remains open. |
| Native transient tasks and durable world | Whole encoded session/RNG restore; tasks/target/security teardown, fresh Tutorial, retained files/codes/mission/mail/score/log facts; no implicit saves. | L3c now compares complete records across recurring session/process restarts and existing bank/mail UI; native runtime remains unverified. |
| Wrong actions, identity, failure and cancellation | Progression, replay, task/connection, mail candidate/publication and storage contracts cover rejected observations, stale targets, provider errors without fallback and ownership cleanup. | These scoped checks do not establish every native failure path. |
| Localization and text ownership | [Installed en-xa onboarding/chapter one](evidence/installed-localized-journey.md), [Desktop/custom catalogs](evidence/installed-localized-desktop.md) and later chapters cover both layouts on Linux. UTF-8 drafts survive logoff, restart and catalog removal. English fallback and fixed-width limits are recorded. | Local physical input/IME remains open. Broad language/RTL coverage is not established; other-platform walkthroughs are deferred. |
| Visible running-program row | T13c1 checks the completed CPU lesson with Finance and Software closed; other cases retain Software open. Software renderer and both retail layouts on macOS/Metal show name/bar/hint. | The supplied missing-row failure remains unexplained. No production fix is claimed. |
| Interactive focus, movement and cleanup | Installed Linux/X11 journeys use generated OS pointer/key events against the real window, including daemon dragging, navigation, logoff, fresh login and F12 shutdown. [Cocoa readiness](evidence/cocoa-input-readiness.md) observes the window and verifies F12 shutdown, including a focused-window recheck. | Cocoa generated pointer coordinates miss the requested target before control dispatch, including after activation; its walkthrough remains incomplete. These checks do not establish physical input/IME. |
| Intro/music continuity and UI audio | Existing decoding/refill, queue and scoped UI-audio contracts. Tutorial acceptance uses dummy audio. | Actual listening and the reported intro stutter acceptance remain open. |
| Development platform | [Current platform checks](evidence/current-platforms.md) record 177/177 local Dev contracts on Intel macOS at 0101351 and focused caption checks at 0559bcc. Historical Linux results remain evidence. | Use native macOS checks only. Windows/Linux, hosted CI and other architectures are deferred unless explicitly requested; missing results do not block development or retirement. |
| Original migration acceptance and retirement | [Migration record](migration-result.md), [ownership contract](script-boundary.md), [current install/notices audit](evidence/installed-content-audit.md) and [plan](../PLAN.md). | L4a inventory and M14b6 install checks are complete locally; required local runtime/physical/audio checks remain. Other-platform results are not retirement gates. |

## CPU-row comparison and interactive attempt

The default whole-tour case now reaches the CPU lesson without opening Software.
Other cases retain the previously checked open menu and its native captured
category availability. The row must draw in both states; chapter one's narrative
has no menu-open objective. Chapter two opens a fresh menu when absent and
refreshes retained pre-purchase availability only when needed. No game/UI
production code, Lua rule, catalog, runtime, fingerprint or saved field changes.
HE_TUTORIAL_SEQUENCE_CAPTURE writes separate
cpu-en-software-closed.bmp and cpu-en-software-open.bmp checkpoints.

A fresh installed-app attempt used Cocoa/Metal, dummy audio and disposable
profiles/preferences outside Git. Desktop inventory showed the app running.
Exact-path attachment timed out after 15 seconds; re-observation confirmed it
was still running. Bundle-ID attachment reported ambiguity between build/asan,
build/dev, build/release and out/dev. No usable game AX state or desktop screenshot
was returned and no game input was sent. The disposable process was stopped via
SIGTERM and exited zero. This is an attachment limitation, not a reproduced game
failure or a completed interactive walkthrough.

L4b5a1's [fresh Cocoa attempt](evidence/cocoa-input-readiness.md) now attaches and
observes the exact installed window. It exposes a different limitation: SDL
queues each generated press/release at different client positions. F12 exits
both attempts cleanly. No engine fix or completed walkthrough is claimed.
L4b5a2 additionally verifies focus before clicking; both SDL coordinates still
miss the intended control. Initial inactivity alone does not explain the input
failure. No native mouse or IME defect is inferred from these generated events.

The [local keyboard check](evidence/cocoa-input-readiness.md#local-keyboard-entry-2026-11-13)
uses Tab to reach the login fields without pointer input. Option+E followed by E
commits Café and Tab retains it while moving to Code. F12 exits zero with empty
logs and profile directories. Cancellation remains unverified, as do physical
input, CJK candidate selection and the complete Cocoa tutorial walkthrough.
The [event-delivery check](evidence/cocoa-input-readiness.md#composition-event-delivery-2026-11-13)
finds that generated Escape clears preedit and emits text input without an Escape
key-down. It does not exercise the game's Escape cancellation branch or establish
a physical-keyboard failure. No control or SDL patch is made.

## Remaining acceptance

1. Continue locally with an installed Cocoa walkthrough using disposable state.
   Establish usable window input/observation first, then check default/custom
   views, focus, daemon movement, cleanup and saved restoration. Attachment now
   works, but the observed pointer delivery mismatch must be resolved first.
2. Record physical input and IME composition/cancellation separately from
   generated events. Revisit the CPU/Finance lesson in the user's launch path.
   The current row checks pass, but they do not explain the supplied failure.
3. Listen to new-agent intro/music continuity and UI audio on a real device.
   Dummy audio and PCM/queue contracts do not resolve the reported stutter.
4. Reconcile the required local results with the migration acceptance, current
   notices/distribution inventory and [execution queue](WORK_QUEUE.md). Retire
   PLAN/PROGRESS only in a final slice after the required gates pass.

L3 recurring default/custom restart/UI acceptance is complete locally. Native
interactive first-paid-date timing and full native raster/audio comparisons
remain unverified limits; these checks do not expand the tutorial into a full
game simulation. General missions, log tools, gateway exchange, retail-save
import, arbitrary stateful Lua providers and online pack distribution remain
outside this plan. Keep both plans active without repeating already completed
journeys as their next action. Do not run further Windows/Linux tests or pursue
hosted/other-architecture results during development without an explicit request.
