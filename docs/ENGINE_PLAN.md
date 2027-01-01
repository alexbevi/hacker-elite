# Run the game from Lua

**Goal.** Change the game without rebuilding the engine. A contributor should
be able to add a screen, wire it to a new game action, schedule a consequence,
save, quit and see the consequence after restore using only pack edits.
This includes the default game. It must use the same public interface as a
replacement pack.

[Engine direction](../ARCHITECTURE.md#engine-direction) sets the target.
[Script ownership](script-boundary.md) describes what runs today. This is a
new migration plan. The old screen-specific host functions stay retired.

## Start with the edit loop

Use the [source pack check](TESTING.md#edit-a-source-pack-without-rebuilding)
to measure the same saved action across a catalog edit and a gameplay edit.
Reuse checkpoints for subsequent screens so iteration skips onboarding.

Extend [development reload](content/runtime.md#development-reload) as screens
move. Keep view replacement independent of the running simulation. For
simulation code, its dependencies or schema changes, restore the session from
a checkpoint with a fresh selection. Never patch closures in a running world.

## Iteration benchmarks

Use the [iteration benchmarks](TESTING.md#iteration-benchmarks) to compare
the same Help layout, loan rule and native edits at migration checkpoints.
Keep build settings and fixtures fixed. Report each trial and the median
after one warmup, with first-frame and process-exit measurements separate.

## Lua source layout

Each pack owns its Lua source under `packs/<pack-id>/src/`. Launch with the
pack root containing `manifest.json`. Keep the English catalog beside `src/`.
The [base game](../packs/hacker-elite/manifest.json) uses `hacker-elite` as its public ID.
Put rules in their owning domain under `src/game/`, application wiring under
`src/app/`, and views and widgets under `src/ui/`.

```text
packs/hacker-elite/
  manifest.json
  locales/en.json
  src/
    app/main.lua
    app/frontend/input.lua
    app/desktop/frame.lua
    game/bank/loan_terms.lua
    game/bank/loan_interest.lua
    game/session/clock.lua
    game/missions/generation.lua
    ui/screens/help.lua
    ui/screens/news.lua
    ui/widgets/list.lua
tests/
  lua/
    game/bank/loan_terms_test.lua
    game/bank/loan_interest_test.lua
    ui/screens/help_test.lua
  fixtures/
```

Apply the [Lua module design guidance](content/runtime.md#lua-module-design)
as each domain moves. Keep its data, rules and migrations together. The
application wires screens to commands. Screens own navigation and compose
widgets. Widgets report actions without knowing game rules. Simulation
modules must run without importing the application or UI.
Declare [private view modules](content/runtime.md#private-view-modules)
separately from public replacement targets in the manifest.
Keep tests and fixtures outside the installed pack. Test edits must leave
gameplay identity unchanged. A selected rule replacement still contributes to it.

Group modules by domain. Update the
[inventory](runtime-inventory.md) and links as each family moves. Read fixture
sources through their manifest declarations. Replace source-text substitutions
with explicit test providers.

## Gameplay tests in Lua

Put all game-specific tests in Lua. Use the [headless runner](TESTING.md#gameplay-tests-in-lua)
for selected rules, screens and full gameplay scenarios. Keep fixtures
independent of the implementation. Exercise default and replacement packs.

- **Rule tests** call a selected export with small inputs and independent
  expected values. Pure rules need no window, world generation or retail data.
- **Scenario tests** use a synthetic state, fixed clock and seed. Drive real
  commands, input and time. Assert game and view outcomes, including reload
  and save/restore where relevant. Add the generic runner operations needed to
  exercise those paths. A missing runner operation is unfinished migration work.
- **Engine tests** may use C++ for generic behavior such as bindings, resource
  limits, lifetime, atomic storage and rendering. Use synthetic inputs and
  keep these tests independent of Hacker Elite rules, screens and assets.
  C++ or Python harnesses may provide generic setup and process control for a
  Lua scenario. Lua owns its game-specific inputs and assertions.

<a id="retire-redundant-c-gameplay-tests"></a>

### Retire superseded gameplay tests

In each migration slice, review the affected Lua, C++ and Python tests.
Keep a meaningful case for each distinct behavior and failure path. Move
gameplay assertions and scenarios into Lua, preserving useful coverage.
Remove the superseded C++ and Python assertions and any extraneous or
duplicated cases in the same slice. Delete unused drivers, fixtures and
CMake registrations. Strip game-specific assertions from mixed tests and
keep their distinct engine coverage in engine-scoped tests.

## Event pump and dispatch

The shared [native SDL pump](../src/engine/event_pump.h) owns blocking waits
and delivers each SDL poll batch in order. Both executables stop delivery when their
application accepts close. The native loops retain thread affinity, window
lifetime, device events and presentation. Lua owns the application's event
handlers, timers and update sequence. It returns the
next wake request and whether the view changed. C++ waits until input or the
earliest requested wake, including native audio and worker service needs.

| Path | Mechanism in C++ | Decision in Lua |
| --- | --- | --- |
| Input | Normalize coordinates, keys, text, composition and pointer events. Maintain capture, IME and live control identities. | Route to the modal, focused field, window or shortcut. Choose whether to consume, navigate, issue a command or request a save and close. |
| UI time | Supply monotonic ticks, wake at a requested time and retain the last display list. | Schedule transitions, reveal, music, cues and redraws. Cancel work when its screen closes. |
| Game time | Supply elapsed samples, exact arithmetic, RNG state and ordered queue operations. | Choose speed, pause, progression, event eligibility, recurrence and consequences. Run the same handlers in headless tests. |
| Signals | Deliver ordered results once after successful publication. Retire subscriptions with their owner. | Decide which views change, which sounds play and which follow-up actions to enqueue. |

Preserve these ordering constraints while replacing
[Frontend](../src/app/frontend.cpp) and [Desktop](../src/app/desktop.cpp).

- Present the prepared frame. Drain input in order. Resolve each target against
  the current view after the previous event completes. A modal opened by the
  first click must affect the second. Discard callbacks for retired controls.
  Stop on accepted close, including two queued releases. A failed exit save
  leaves the application able to recover.
- Run due presentation timers after input and before idle work. Preserve
  [strict timer expiry](evidence/frontend-screen-lifetime.md) and the final
  animation frame. Music and input continue while the game is paused.
  A wakeup is an opportunity to check time, never an automatic game tick.
- Advance the [session clock](evidence/session-clock.md) before world work.
  Preserve the held clock during a pending worker result. Keep the
  [due prefix](../src/game/world_schedule.cpp), tie order, clock shifts and
  [conditional second pass](content/mission-scheduling.md#dispatch).
  Do not turn an overdue frame into a catch-up loop.
- Keep each VM on its owner thread. Workers use private simulation instances.
  Results return through [revision and sequence checks](../src/game/session_world_updates.h).
  Queue follow-up actions after the current dispatch. Avoid reentrant handlers
  and simulation order determined by UI subscriptions.

Start with one normalized event per dispatch. Batch drawing and list reads
first. Batch input only if measured overhead warrants it and the same ordering,
focus, cancellation and close tests still pass.

## Runtime changes as features need them

**Pack composition.** Use [private view imports](content/runtime.md#private-view-modules)
and [private behavior imports](content/runtime.md#private-behavior-modules)
for shared code within each domain. Keep dependency graphs bounded and
report the failing source. Reserve public exports for actual extension points.
Do not turn every helper, screen or new game event into an engine feature flag.

**Two scopes.** Presentation receives read-only projections, local UI state
and permission to submit commands. Simulation owns the world and accepts
commands only after checking current authority. Use separate capabilities and
VM state. Neither scope gets unrestricted I/O or native pointers. Hash the
simulation dependency closure, including shared modules it reads. Pure UI,
translation and layout edits must leave gameplay identity unchanged. Update
the runtime contract, staging and installation with each exposed API change.

**Drawing and data.** Extend the [scalar interface](../src/scripts/program.h)
only for needed records and arrays. Bound depth, count, bytes and native work.
Give Lua text measurement, clipped drawing, images, hit regions, resource keys
and batched submission. Keep layout, widgets, styles and asset selection in Lua.
Cache shaped text and textures natively. Pass visible rows or changed records,
never the entire world each frame. Keep retail lookup precedence, decoding,
text boundaries, audio mixing and device callbacks native.

**Atomic changes.** Start with [prepared commands](../src/game/session_command.h).
Lua composes operations on a private candidate. Validate references, preflight
views, recheck authority and commit once, including RNG and future events.
Save before terminal publication. Failure discards staged writes, cues and UI
changes. Keep accepted state explicit so rejected Lua table mutations cannot
leak into the next call. Preserve provider failure without implicit fallback.

**Durability.** Keep the current [save contract](content/sessions.md#saves-and-compatibility)
during UI work. Move one domain at a time to
[pack-defined records and events](content/sessions.md#pack-simulation).
Keep field and event names stable across releases. Lua supplies semantic validation and
migrations. C++ enforces structural limits, reference integrity, generation
checks, encoding and atomic storage. Migrate a private candidate after decoding.
Preserve dormant pack data. Use the
[recurring interest replays](evidence/recurring-interest.md) to check existing
deadlines and effects across process restarts. Reject an unavailable required
schema or handler without writing. Never serialize a VM, closure or UI handle.

## Native source and retirement baseline

At `569de5a48`, the tracked production tree contains **109,195 nonblank
native source and header lines** in `src/` and **19,501 nonblank Lua lines**
in `packs/hacker-elite/src/`. Counts use `git ls-files`, include comments,
and exclude tests, tools, vendor code, build output and assets. Native
suffixes are `.cpp`, `.cc`, `.cxx`, `.h`, `.hpp` and `.mm`. Pack Lua
includes 5,572 lines in `game/`, 7,754 in `ui/`, 1,971 in `app/` and 4,204
in root-level modules. The manifest declares 302 behaviors and 321 public
views. A declaration can use shared code.

The native count includes 53,451 lines in `src/game`, 34,917 in `src/app`
and 12,293 in `src/ui`. Those directories mix policy, binding and native
mechanisms. The standalone macOS `pack-engine` build compiles 17 local
translation units through [its target graph](../cmake/PackEngine.cmake),
including the C VM bridge. The game still launches through its separate
frontend and session targets. The current standalone host runs the
[synthetic engine acceptance](TESTING.md#standalone-pack-engine). The base
game needs the remaining ports described below.

| Audited native group | Nonblank lines | Migration boundary |
| --- | ---: | --- |
| Agent Directory, Revelation Tracker and IP Lookup windows | 598 | Continue moving the task declarations and model bindings behind the shared canvas presenter. Preserve immutable row snapshots, report and editable field support, and checked command publication. |
| Voice Analyser, gateway device, security bypass, password breaker and file-tool windows | 3,273 | Consolidate per-window construction, routing and update loops. Retain native media, input and atomic file operations behind shared bindings. |
| Trace Tracker, progress tool and Decypher panel drivers | 521 | Retire tool-specific presentation dispatch after the common panel can consume pack-selected views and semantic task updates. |
| Task panel, progress view, canvas, task window interface and text input | 3,004 | Reuse focus, input composition, canvas commands and publication. Move remaining game vocabulary out of these shared mechanisms. |
| Desktop, Frontend, LocalFormPane, PublicServicePage and RemoteView | 15,102 | Extract complete routes and pane owners. Keep transactional replacement and platform input. Lua already selects many routes, so count deleted adapters when a family moves. |
| Task registry, CPU policy bridge, GameSession, scheduled dispatch and WorldSchedule | 6,493 | Keep validated publication, bounded queues and deterministic clock/RNG access. Move task registration, game-specific dispatch and saved game schemas into the pack as their callers move. |

Groups count implementation files and headers for the listed components.
The first three groups bound the immediate task-window consolidation
opportunity at **4,392 lines**. The simpler first family contains **598 lines** across three
controllers. These are gross counts. Subtract new shared mechanisms and
retained fact/command bindings when reporting net removal. The larger
orchestration and simulation groups need responsibility-level splits before
they can support a whole-engine deletion estimate.

Keep blocking waits, wakeups and ordered delivery in the
[SDL pump](../src/engine/event_pump.h). Lua should choose what an event means
and when the next wake is needed. Keep drawing, input composition, decoding,
device lifetimes, checked publication and atomic storage native behind
game-independent APIs. Resource selection, screen layout, catalog choices,
event reactions and game rules belong in the pack. Save migrations keep
[schema and owner compatibility](content/sessions.md#saves-and-compatibility).

Agent Directory, Revelation Tracker, and IP Lookup and Probe share the canvas
task host. These ports retired 598 gross native lines in dedicated window
classes and cut **61 nonblank native lines net** across the controllers,
shared host, data bindings and desktop call sites. The file-tool window family also uses the
common canvas for control ownership, pointer callbacks and drawing scope.
Control and caption consolidation in the file-tool family cut a further
**43 nonblank native lines**.

Trace Tracker, Motion Sensor and Gateway Nuke use the shared canvas presenter.
Their checked models supply live captions, signals and commands. The Trace
Tracker reload scenario exercises the default layout, a replacement and
window retirement through Lua.

The queued board housekeeping rule selects news and offer removals in Lua.
The [saved event check](content/mission-scheduling.md#type-8-housekeeping)
compares default and replacement selection across restore.

The HUD header declares its caption refresh policy during Lua composition.
The host reuses the accepted policy on each frame and replaces it with the
rest of the header during a successful reload.

The membership fee calculates NPC balances in Lua. The settlement host verifies
the selected account and captured balance before publishing the replacement and
receipt in event order.

The campaign recovery gate is a pack-state value. The game save reader
imports the historical boolean and the compatibility bindings share the
canonical value with the Lua campaign.

## Next checkpoint

**Retire a dedicated native adapter in scheduled dispatch.**
The queue uses pack event IDs. Have a selected Lua handler compose the effect
through checked state operations so the native adapter can go away. Verify
that checkpoints before and after dispatch preserve the queued deadline,
ordered effects and RNG under the default pack. Exercise a replacement from
the same saved checkpoint.

## Desktop and core simulation priorities

Move the desktop and core gameplay ahead of further standalone screen
conversions. Alternate small desktop and simulation slices where they share
an end-to-end path.

1. **Desktop shell.** Extend [live reload](content/runtime.md#development-reload)
   to panes, mail, maps and task windows. Keep the live clock and checked
   command publication while replacing pack-owned layout and actions.
2. **Core simulation dispatch.** Use [pack event handlers](content/mission-scheduling.md#handler-registration)
   for queued world updates. Let the pack own eligibility, effects and
   recurrence. Compare saved state and ordered effects across restart, and
   remove the migrated C++ dispatch branches. Expand by domain through tool
   and task progression, missions and the campaign.

Move the affected gameplay tests to Lua and retire superseded tests in each
slice. Resume other screen families after the desktop and simulation paths
are established, or when a screen is needed to exercise one of those paths.

## Delivery order

Split independent behavior changes into separate commits.
Use [view selection](content/runtime.md#presentation-views) for migrated
screens. Keep gameplay providers free of presentation capabilities.

| Checkpoint | Observable acceptance |
| --- | --- |
| Application | Move remote pages, panes, HUD, maps and desktop routing by family. Move the initial screen, canvas, intro, music, login, onboarding and shutdown behind the pack entry point. Keep bootstrap errors usable without a functioning pack. Check focus, composition, drag capture, restore and exit. |
| World | Move task and world dispatch, generation, security, finance, missions and campaign by domain. Compare saved facts, RNG, event order and outcomes against existing replays. Move game feature prerequisites and schema definitions out of the engine loader. |

For each slice, [move gameplay assertions and remove superseded tests](#retire-superseded-gameplay-tests).
When a component supports multiple instances, exercise two in the same VM.
Change or close one and verify the other still behaves independently. For
a shared rule, exercise its callers with the same replacement to catch copied
policy.
A screen migration is complete when the pack owns its registration, routing
and actions, and its dedicated C++ controller, route and bindings are gone.
For each gameplay domain, prove a new mission, tool or event can be declared
and exercised with pack edits alone. Remove the corresponding native enum
cases, registrations and dispatch branches as their owners move.
Use the [runtime inventory](runtime-inventory.md) to find remaining owners and
[focused checks](TESTING.md). Preserve native evidence and default/custom
coverage per slice. Test input order, timer equality, pause, idle wakeups and
worker completion before changing the outer loop. Compare input-to-present
latency and [played-save timings](TESTING.md#played-save-benchmark) on the
same workload. Track shared engine additions separately from deleted feature
code. Revisit the interface when a second screen needs another bespoke host.

**Completion test.** Keep the synthetic pack check and run the base game
through its existing acceptance journeys. Verify the engine target builds
without Hacker Elite headers or targets. It may interpret manifest declarations,
dispatch by ID and validate against a supplied schema. Keep specific views,
missions, tools, scripts, feature IDs and save schemas out of the engine.
Isolate any required legacy save reader at the game import boundary. Measure
progress by pack-only changes verified and native dependencies removed.
