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

Capture the baseline now, before removing the Help adapter. Repeat the same
workloads when evaluating the migration. Record the revision, host, build
configuration, commands and fixture. Use at least five measured trials after
one warmup and report the median and individual times.

| Workflow | Start and finish | Baseline workload |
| --- | --- | --- |
| Screen edit to visible result | From an on-disk Lua edit through reload and the first frame showing the change. | Change one Help layout property, trigger F5 and verify the changed frame. |
| Rule edit to visible result | From an on-disk Lua edit through session launch, checkpoint restore and the first frame showing the changed outcome. | Change the loan interest rule and restore just before a charge. Verify the new amount in the notice. Reuse the [editable pack fixture](TESTING.md#edit-a-source-pack-without-rebuilding). |
| Native edit to passing focused test | From a saved C++ change in an already configured build through the incremental build and successful test. | Use the [standalone engine build](TESTING.md#standalone-pack-engine). Alternate the same small edit in a pack-runtime source file and run `pack-engine-contract`. Record build and test times separately and list the rebuilt targets. |

Automate the edit and verification where practical. For the pack edit cases,
use the same executable and verify its digest. Record any headless or
process-exit proxy separately from first-frame latency. For native iteration
use the same build type, parallelism and compiler cache settings in each
comparison. Keep clean build measurements separate if collected. Retain the
commands and baseline results with the revision so later slices can repeat
the comparison.

## Lua source layout

Each pack owns its Lua source under `packs/<pack-id>/src/`. Launch with the
pack root containing `manifest.json`. Keep the English catalog beside `src/`.
The [base game](../packs/hacker-elite/manifest.json) uses `hacker-elite` as its public ID.

```text
packs/hacker-elite/
  manifest.json
  locales/en.json
  src/
    app/main.lua
    game/bank/loan_terms.lua
    game/bank/loan_interest.lua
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

Use the [headless runner](TESTING.md#gameplay-tests-in-lua) to move
gameplay assertions with their rules. Keep fixtures independent of the
implementation. Add scenario operations as the engine exposes them.

- **Rule tests** call a selected export with small inputs and independent
  expected values. No window, world generation or retail data for a pure rule.
- **Scenario tests** start from a synthetic state with a fixed clock and seed.
  Drive real commands and advance time. Assert accepted facts, event order,
  notifications, rollback and continuation after restore. Keep gameplay
  assertions in Lua as the corresponding operations become available.
- **Engine checks** retain C++ coverage for binding errors, limits, exact
  arithmetic primitives, cancellation, lifetime, codecs and rendering.
  Keep process restart and end-to-end UI checks. Python can still prepare
  external fixtures and orchestrate processes.

### Retire redundant C++ gameplay tests

In each migration slice, review the affected C++ tests and move gameplay
assertions into Lua as the corresponding behavior moves. Verify equivalent
coverage of the existing cases, including replacement and failure cases where
applicable. Remove the duplicated C++ assertions in the same change. Delete
the test source and CMake registration if no distinct coverage remains.

For mixed tests, retain assertions that cover a different boundary, such as
native bindings, rejected transactions, process restart or rendering. If a
gameplay assertion still needs a capability the Lua runner lacks, keep it and
identify the missing capability in the slice handoff.

## Event pump and dispatch

Keep the blocking wait, SDL queue, thread affinity, window lifetime, device
events and presentation in [the native loop](../src/app/main.cpp). This lets
the process sleep when idle and recover from a broken UI script. Lua owns
the application's event handlers, timers and update sequence. It returns the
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
  [conditional second pass](../src/game/scheduled_world_dispatch.cpp).
  Do not turn an overdue frame into a catch-up loop.
- Keep each VM on its owner thread. Workers use private simulation instances.
  Results return through [revision and sequence checks](../src/game/session_world_updates.h).
  Queue follow-up actions after the current dispatch. Avoid reentrant handlers
  and simulation order determined by UI subscriptions.

Start with one normalized event per dispatch. Batch drawing and list reads
first. Batch input only if measured overhead warrants it and the same ordering,
focus, cancellation and close tests still pass.

## Runtime changes as features need them

**Pack composition.** Extend [private view imports](content/runtime.md#private-view-modules)
to a separate set of simulation modules when rules need shared code.
Keep dependency graphs bounded and report the failing source. Call shared
Lua functions directly inside a domain. Reserve public exports for actual extension points.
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

## Next checkpoint

**Remove one existing screen adapter.** Start with
[Help](../src/app/help_page.cpp). Use the [pack entry and view interfaces](content/runtime.md#standalone-applications)
for registration, navigation and action routing through the normal game path.
Preserve catalog lookup, scrolling, the authorization checks and the prepared
mail command. Delete the dedicated C++ controller, route and screen bindings.
Run [Help](../tests/help_page.py) with default and replacement views, verify
F5 and one mail publication, and keep the independent
[standalone pack check](TESTING.md#standalone-pack-engine) passing.

## Delivery order

Continue with these checkpoints after the pack entry point and first
adapter removal. Split independent behavior changes into separate commits.
Use [view selection](content/runtime.md#presentation-views) for migrated
screens. Keep gameplay providers free of presentation capabilities.

| Checkpoint | Observable acceptance |
| --- | --- |
| Application | Move remote pages, panes, HUD, maps and desktop routing by family. Move the initial screen, canvas, intro, music, login, onboarding and shutdown behind the pack entry point. Keep bootstrap errors usable without a functioning pack. Check focus, composition, drag capture, restore and exit. |
| World | Move task and world dispatch, generation, security, finance, missions and campaign by domain. Compare saved facts, RNG, event order and outcomes against existing replays. Move game feature prerequisites and schema definitions out of the engine loader. |

For each slice, [move gameplay assertions and remove redundant C++ tests](#retire-redundant-c-gameplay-tests).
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
