# Keep Lua focused on game logic

Follow the [local-only development policy](../../ARCHITECTURE.md#development-verification):
use native macOS checks. Windows/Linux tests, test hosts and hosted CI are deferred
unless explicitly requested and do not block development or plan retirement.
Older platform-gate statements in this historical note are superseded.

Status: ownership correction is complete through L1d19 and L2a/L2b. The user has activated
tutorial execution and all outstanding migration work. The maintained
[execution queue](../../docs/WORK_QUEUE.md) orders the remaining work. All three
tutorial chapters and task/CPU controls pass local automated checks; physical,
listening and platform acceptance remain open. L3a recovers native loan interest;
L3b1 supplies selected candidates; L3b2 persists the deadline with explicit selected
new/legacy seeding. Shared-world publication is next.
The
[audit](../../docs/script-boundary.md) and
[plan](../../PLAN.md#lua-ownership-correction) retain their acceptance contracts.
This note preserves the original ownership decision rather than an obsolete
handoff to L1c8.

## User decision

Lua should control game logic and the gameplay update rules. C++ should own
UI/UX flow and functional mechanisms. The user explicitly rejected Lua-owned
UX flow after reviewing the current implementation.

The accepted end-to-end condition is:

> A custom Lua pack changes a recurring gameplay rule, its consequences survive
> save/reload deterministically, and the existing C++ UI displays those
> consequences without modification.

## Intended ownership

- Lua owns game-state decisions: initialization, simulation rules, gameplay
  timing, conditions and outcomes, using validated host operations and the
  session clock/RNG.
- C++ owns the platform/frame loop, deterministic dispatch mechanisms, input,
  widgets, screen and pane navigation, menus, focus, presentation timing,
  animations, UI sound cues, resource/device operations, storage and integrity.
- Rules report semantic outcomes such as mail delivery. C++ decides whether
  and how to show a notification, play a cue or change a view.
- Display text remains in localizable catalogs. Choosing game-authored narrative
  content can be a game rule; choosing its UI presentation belongs to C++.

## Current gaps

The current implementation has real Lua initialization and clock policy, but
also Lua navigation, caption timing, menu behavior and UI cue requests. Existing
replacement contracts expose these UX decisions. They need deliberate migration,
not silent reinterpretation.

The clock only returns a date increment. There is no general world-event
simulation, task/mission execution or persistent Lua-provider state API yet.
Completing the original source-migration acceptance checklist does not establish
the accepted gameplay condition above.

## Queued scope and status

1. L0 complete: recheck the tree and classify the behavior IDs and host APIs
   into game rules, UX controllers and mixed responsibilities. Record the
   destination C++ owner for each UX responsibility.
2. L0 complete: update [architecture](../../ARCHITECTURE.md), [pack contracts](../../docs/CONTENT_PACKS.md),
   [working agreement](../../AGENTS.md), [plan](../../PLAN.md),
   [acceptance record](../../docs/migration-result.md) and progress to make the
   ownership decision explicit. Distinguish current implementation from target
   ownership and preserve historical evidence.
3. L1a complete: login help is C++/catalog-only under base 0.59.0/runtime v59.
   Its behavior/host and Lua example are retired; timing, translation identity,
   cancellation and old-session rejection are checked.
   L1b1 Exit also retires its UX host/example under base 0.60.0/runtime v60.
   L1b2 retires the three navigation providers under base 0.61.0/runtime v61.
   L1b3 retires roster selection under base 0.62.0/runtime v62.
   L1b4 retires retirement under base 0.63.0/runtime v63.
   L1b5 retires load feedback/restore hosts under base 0.64.0/runtime v64.
   L1b6 retires startup routing under base 0.65.0/runtime v65.
   L1c1 retires About under base 0.66.0/runtime v66.
   L1c2 retires menu under base 0.67.0/runtime v67.
   L1c3 retires membership under base 0.68.0/runtime v68.
   L1c4 retires registration under base 0.69.0/runtime v69.
   L1c5 retires gateway selection under base 0.70.0/runtime v70.
   L1c6 retires explanation under base 0.71.0/runtime v71.
   L1c7 retires gateway connection under base 0.72.0/runtime v72.
   Remaining L1/L2: move UX controllers into C++ in reviewable slices. Separate
   mixed game rules from presentation. Preserve native behavior, localization,
   ownership, cancellation and error handling; remove obsolete Lua UX APIs as
   their consumers migrate. Do not retain a second active rule.
4. Required in each implementation slice: version changed script contracts and
   gameplay identity. Record save compatibility explicitly; do not silently
   convert or discard state.
5. L3a now recovers [native recurring loan interest](../../docs/evidence/loan-interest.md).
   L3b1 supplies its selected candidate rule and reuses selected loan terms.
   L3b2 persists the deadline and prepares only missing new/legacy schedules.
   L3b3 must publish through shared-world/C++ preflight. Keep UI flow in C++. Then prove
   the accepted condition with default and custom providers. Do not invent a
   gameplay rule just to demonstrate the scripting mechanism.

Use the repository's evidence and slice workflows for implementation. Re-run
relevant local acceptance checks after ownership changes. Other-platform execution
is deferred; the help result is bounded to its recorded checks.

L0 changed documentation and workflow guidance only. L1a retires the first UX
API and versions its identity; it introduces no saved-state schema or converter.
The remaining implementation and acceptance work is tracked in PLAN/PROGRESS.
