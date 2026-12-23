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

**Next slice.** Run the same executable against an editable source pack.
[Normal launch](../src/app/default_launch.cpp) discovers the
staged base pack. The development path already accepts a base directory through
[`--login`](../src/app/main.cpp). [Additional packs](../src/app/catalog_login_options.cpp)
use `--pack`. Use disposable profile, retirement and preference directories.

1. Capture a reproducible synthetic checkpoint and input sequence. Use a
   working copy of the base pack. Record its resolved path and the executable
   digest. Compare a baseline, a caption edit and a rule edit from the same
   starting state. The [interest fixture](../tests/recurring_interest.py)
   already pairs translated notices with a [capped rule](../tests/fixtures/rule-packs/org.example.loan-interest/manifest.json).
   Relaunch for each change with no build, install or staging.
2. Verify the observed caption and world change independently. Only the rule
   edit should change gameplay identity. Check malformed source at activation,
   with the provider and source location in the diagnostic and no save write.
3. Make this a short repeatable development recipe using the existing launcher
   and focused driver where possible. Measure edit to visible result, including
   restore. Keep the executable digest fixed throughout. Reuse checkpoints for
   subsequent screens so iteration does not require replaying onboarding.

Relaunch is enough for the first proof. Once two screens share the interface,
add an explicit development reload for presentation modules and catalogs.
Resolve and prepare the complete replacement off to the side. Swap between
dispatches, retire old callbacks and invalidate changed assets. Reject a failed
reload visibly and keep the last accepted view. No duplicate cues or actions.
For simulation code, its dependencies or schema changes, restore the session from
a checkpoint with a fresh selection. Never patch closures in a running world.

## Lua source layout

Each pack owns its Lua source under `packs/<pack-id>/src/`. Launch with the
pack root containing `manifest.json`. Keep the English catalog beside `src/`.
The base game will use `hacker-elite` for both the directory and public ID.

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
Expose only selectable behaviors and entry points through the manifest.
Keep tests and fixtures outside the installed pack. Test edits must leave
gameplay identity unchanged. A selected replacement still contributes to it.

## Pack rename and save compatibility

Make the rename after the edit-loop baseline and before moving individual
domains. Capture synthetic profiles, save slots and quicksaves with the old
build first. Keep those inputs independent of the new writer.

1. **Support short IDs.** The [loader](../src/content/content_pack.cpp)
   requires at least two dot-separated components. Allow one or more for
   every pack, preserving component validation and existing dotted IDs.
   Test selection, qualified references, dependencies, translations and
   replacements with both forms. Reject duplicates and malformed IDs.
2. **Move the tree.** Move `packs/org.hackerelite.base/scripts/` to
   `packs/hacker-elite/src/` with its filenames intact. Move the manifest,
   catalog and pack README to the new pack root. Update relative paths,
   [staging and installation](../CMakeLists.txt), [launch discovery](../src/app/default_launch.cpp),
   [workflow paths](../.github/workflows/build.yml), fixtures and links.
   Verify source, staged and installed launches from clean destinations.
   A changed script path already changes the diagnostic gameplay digest.
3. **Switch the public namespace with the legacy reader.** Set the manifest
   ID to `hacker-elite` at version `0.1.0`. Update dependencies, translation
   namespaces, replacement targets, provider lookups, qualified catalog keys
   and campaign ownership together. For example, the new rule ID is
   `hacker-elite:bank.loan-terms`. Keep local names and signatures stable.
   Update pack authoring guidance and bundled test providers. Diagnose stale
   external dependencies explicitly. Reserve the old ID against reuse once
   the rename ships. Do not install two base packs.

For existing saves, verify the original checksum and [profile identity](../src/profiles/standalone_onboarding.cpp)
before conversion. Preserve the captured selection and digest as historical
metadata. In the [record reader](../src/game/session_record.cpp), map the exact
legacy owner `org.hackerelite.base` to `hacker-elite` on a private candidate
before resolving references. Cover behavior and catalog IDs in nested text,
campaign namespaces and qualified mission definitions in active jobs and
offers. Preserve other packs, raw player text and ordinary strings. Reject
colliding owners or unresolved required references without writing.

Restore must leave the files untouched. New profiles use the new identity.
The next normal save writes current references through the existing
[generation and slot checks](../src/game/session_storage.cpp). Test old and
new slots together, recovery after a failed write and a second process
restart. Compare rendered mail, mission state, campaign values, clock, RNG
and pending event order with the old baseline. Include a replacement provider
and a translation. Keep the old name confined to compatibility inputs,
conversion and historical evidence after migration.

Then group modules by domain, starting with loan terms. Update the
[inventory](runtime-inventory.md) and links as each family moves. Read fixture
sources through their manifest declarations. Replace source-text substitutions
with explicit test providers.

## Gameplay tests in Lua

Build one headless runner against the engine's pinned Lua runtime. Keep the
runner generic. Lua owns the inputs, actions and expected results. Adding a
case or suite should require only a test file. Use a separate test context to
invoke production exports through [normal selection and activation](content/runtime.md).
Keep test helpers out of production VMs and give each case fresh state.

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

Discover `*_test.lua` files under `tests/lua` in stable order at run time.
Register one case-selectable CTest group with [the existing helper](TESTING.md#build-and-run-a-focused-selection).
Support direct execution of the built runner for the edit loop. A named case
and the full group must run the same code. Reject an empty selection and
report the case, source location and failed expectation. Editing or adding a
Lua test must work without reconfiguring CMake, compiling or staging files.

**First transfer.** Move the ten [loan rate vectors](../tests/bank_account.cpp)
and [custom rate](../tests/fixtures/rule-packs/org.example.loan-terms/manifest.json)
expectations into Lua. Preserve the [independent thresholds](evidence/bank-loan-terms.md).
Check that changing the 3,000 boundary in a disposable pack fails the focused
case and the group. Restore it and compare both suites before removing only
the duplicated C++ assertions. Keep signed argument transport, rejection,
cancellation and account presentation in `bank-account-contract`. Repeat this
split for [interest](../tests/bank_loan_interest.cpp) and later game domains.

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

## First vertical slice through the engine

Embed one Lua view in the existing [remote page](../src/app/remote_page_input.h)
slot. Keep Desktop responsible for the surrounding session until its own
migration. The proposed interface has three operations.

- **Open** receives a read-only model and initial local state. Lua selects the
  screen and resources. C++ owns a revocable scope for controls and timers.
- **Handle** receives one normalized input, timer or committed result. Lua
  returns updated local state, any command and the next wake request.
- **Compose** uses that state and the model to submit keyed hit regions and
  drawing commands. Recomposition must never issue a purchase or play a cue.

Implement Help navigation and Back locally. For a mailed copy, the simulation
resolves the document ID to approved text and checks access. Reuse the
[existing mail transaction](../src/game/session_mail.cpp) during migration.
Notify the view only after commit. Closing the page revokes its scope.
Reuse the same entry points for News before generalizing to the application.

## Runtime changes as features need them

**Pack composition.** Extend the [existing loader](content/runtime.md) with
declared pack-local Lua modules. Resolve a bounded dependency graph with
explicit replacements, budgets and diagnostics. Call shared Lua functions
directly inside a domain. Reserve public exports for actual extension points.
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
during UI work. Move one domain at a time to pack-defined, versioned records
and event payloads with stable IDs. Lua supplies semantic validation and
migrations. C++ enforces structural limits, reference integrity, generation
checks, encoding and atomic storage. Migrate a private candidate after decoding.
Preserve dormant pack data. Reject an unavailable required schema or handler
without writing. Never serialize a VM, closure or UI handle.

## Delivery order

Each row is a checkpoint. Split independent behavior changes into separate
commits. Before the first presentation API, update the UI restrictions in
[AGENTS.md](../AGENTS.md), [script ownership](script-boundary.md) and the
[pack guide](content/overview.md) together. Distinguish migrated screens from
existing controllers. Keep gameplay providers free of presentation capabilities.

| Checkpoint | Observable acceptance |
| --- | --- |
| 1. Source pack | Complete the edit loop above. Compare each subsequent pack-only variation against its own fixed engine build. |
| 1a. [Pack rename](#pack-rename-and-save-compatibility) | Prove short IDs, move the source tree, then switch the public ID and verify existing saves across restart. |
| 2. Lua source and tests | Move loan terms first. Prove the focused Lua case and full group detect a wrong rate. Add a second test file with the same runner binary and no build changes. |
| 3. Help | Move the [29-page graph](../src/app/help_page.cpp), layout, resources, routing and reveal into Lua. Send only a document ID. Verify eligibility and access outside the view. Exercise all pages, modal input, stale controls, forged IDs, full inbox and saved receipts with `help-page-contract`. |
| 4. News | Compose scrolling rows, selection and reveal with the same primitives. Change the layout and routing in a replacement pack with no new screen-specific C++ binding. Run `news-reader-contract`. Then prove presentation reload and failed reload recovery. |
| 5. Software market | Move [the page](../src/app/software_market_page.cpp) first. Then move purchase composition to Lua. A changed quote refreshes before debit. Test authorization, failure rollback, upgrades, toolbar changes and restored inventory with `software-market-page-contract` and `software-market-contract`. |
| 6. Recurring interest | Let Lua register the event, select accounts, charge, notify and reschedule. Preserve the old saved deadline initially. Match [default and capped replays](evidence/recurring-interest.md) across process restarts. Check equal deadlines, duplicate replies, cancellation and failed publication. |
| 7. Extensible saves | Add a new field and event kind using only a synthetic pack. Migrate an old save, restart before and after dispatch and verify exactly one effect. Exercise missing handlers, malformed records and an inactive pack. No C++ enum, codec branch or manifest feature for the new kind. |
| 8. Application | Move remote pages, panes, HUD, maps and desktop routing by family. Let a pack entry module choose the initial screen, canvas, intro, music, login, onboarding and shutdown. Keep bootstrap errors usable without a functioning pack. Check focus, composition, drag capture, restore and exit. |
| 9. World | Move task and world dispatch, generation, security, finance, missions and campaign by domain. Compare saved facts, RNG, event order and outcomes against existing replays. Move game feature prerequisites and schema definitions out of the engine loader. |

For each family, move the source and its gameplay assertions together.
When a component supports multiple instances, exercise two in the same VM.
Change or close one and verify the other still behaves independently. For
a shared rule, exercise its callers with the same replacement to catch copied
policy.
Delete the displaced controller, handler and adapter as each owner moves.
Use the [runtime inventory](runtime-inventory.md) to find remaining owners and
[focused checks](TESTING.md). Preserve native evidence and default/custom
coverage per slice. Test input order, timer equality, pause, idle wakeups and
worker completion before changing the outer loop. Compare input-to-present
latency and [played-save timings](TESTING.md#played-save-benchmark) on the
same workload. Track shared engine additions separately from deleted feature
code. Revisit the interface when a second screen needs another bespoke host.

**Completion test.** Boot a small unrelated synthetic pack using the same
engine, without the base pack, retail assets or a compiled Hacker Elite entry
screen. Exercise input, drawing, a scheduled change and save/reload. Then run
the base game through its existing acceptance journeys. Review remaining
game-specific C++ dependencies, including startup, feature validation, event
kinds and save codecs. Isolate any required legacy reader from the live game.
The measure of success is which game changes ship without recompiling.
