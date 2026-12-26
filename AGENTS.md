# Hacker Elite working agreement

Hacker Elite is a standalone C++ reimplementation of Uplink for Linux, Windows
and macOS. Preserve native behavior through Ghidra evidence while moving game
rules into scripts and display text into English string tables.
Lua owns gameplay and the screens migrated under the [engine plan](docs/ENGINE_PLAN.md).
C++ owns native mechanisms and the remaining screen controllers. The [ownership contract](docs/script-boundary.md)
and [runtime inventory](docs/runtime-inventory.md) describe the implemented boundary.

## Start here

- Read the ownership overview and affected sections of
  [ARCHITECTURE.md](ARCHITECTURE.md) for standalone decisions. Read the
  relevant sections of [UPLINK-ARCHITECTURE.md](UPLINK-ARCHITECTURE.md) for native
  contracts linked from its native-evidence index.
- For rules, script APIs, catalogs, loading or saves, read the affected contract
  through [the topic index](docs/CONTENT_PACKS.md) and the owning code. Use
  [the runtime inventory](docs/runtime-inventory.md) to find the owner and checks;
  do not load every domain page for a bounded change. Update the
  current contract in place; do not append a slice report or release ledger.
- Read [docs/STATUS.md](docs/STATUS.md) for current scope and open acceptance.
  Follow the user's requested slice; do not restart retired migration queues.
  Inspect Git status and preserve unrelated work before editing.
- Before adding shared functionality, search for an existing implementation.
  Use `rg` for known identifiers and CocoIndex, when available, to search by
  behavior in the active worktree. Refresh the index after edits. Inspect the
  closest implementation and its callers, then reuse or extend it where it
  fits. If a new implementation is needed, explain the behavior the existing
  code cannot cover.
- Use the local [Ghidra workflow](.agents/skills/ghidra-uplink/SKILL.md) for
  behavior recovery and the [slice workflow](.agents/skills/development-slice/SKILL.md)
  to implement and finish one bounded change. Read these files directly if the
  agent does not discover repository skills automatically.

## Work in slices

Use one branch/worktree and its own build directory per active coding task. Reuse
an assigned task worktree; create one before editing when starting in the shared
integration checkout. Keep generated CMake/Ninja files exclusive to that worktree.
Compiler caches and downloaded archives may be shared; configured build trees
and writable dependency sources may not.

Integrate verified commits into the main checkout after checking its status;
preserve unrelated work and refresh only the build targets the slice needs.
Integration ownership does not mean managing other sessions. Ghidra readers may
share the native reference; database mutations and instance switches belong to
the task authorized to perform them.

Work independently. Do not discover, read, poll or message other Codex threads
unless the user explicitly requests cross-thread coordination. A shared
repository, concurrent work or an integration role is not authorization. Use
local Git status, diffs and history to detect overlap. Report an actual conflict
or dependency to the user and continue work that is not blocked.

When cross-thread coordination is authorized, send one concise handoff with the
commit, affected files and required action. Do not broadcast progress, reserve
versions or integration slots, request acknowledgements, or send reminders while
waiting. Reply only when a requested result or new blocker requires action;
receipt alone needs no reply. Stop messaging when the handoff is complete.

For the mission-plan goal, delegate one independent question at a time to a
fresh child when its answer can advance the current slice. Use `mission_lookup`
(Luna, low effort) for a specific source or test lookup, or `mission_evidence`
(Sol, low effort) for a bounded comparison. Supply the worktree, revision,
inputs, question and expected return. The coordinator owns native recovery,
writes, builds, acceptance and integration. Launch a child only when the
coordinator has other work ready. A running replay has its own
[wait command](docs/TESTING.md#background-mission-replays). This delegation
applies only to children created for the current task.

Each slice has one observable result and includes its code, relevant docs and
useful tests. Split a milestone when it contains independently reviewable
behaviors. Fix defects exposed by the slice; keep unrelated cleanup separate.

Verify gameplay mechanics in Ghidra before implementing or changing them.
Record the native trigger, state changes, timing, ownership and error paths.
Existing code and standalone tests can verify the implementation against that
evidence. Leave an unverified mechanic open and record the missing evidence.

The exception is an explicitly requested standalone feature that is known to
have no native equivalent. Record the request, the scope of the departure and
the acceptance criteria in the owning contract. Apply this exception to
the requested addition. User-requested save slots are one example.

## Keep documentation focused

Edit a page only when a reader needs a different decision, instruction or
expectation. Give each fact one home and link to it where needed.

- Architecture owns boundaries, dependencies and build decisions. Domain
  contracts own current behavior and APIs. Change an index when navigation
  changes.
- Put new native observations, adaptations and uncertainties in the relevant
  evidence record. Keep the build, inputs, result and limits needed to check
  the claim. Keep independent expectations in `tests/fixtures`.
- STATUS lists open acceptance and priorities. Active plans give the next
  action, acceptance criterion and any blocker. Remove resolved items. Keep
  completed work and check results in Git and the handoff.
- Before adding a page, identify a durable question no existing page answers.
  Link it from its index. When pruning, preserve unresolved issues, source
  references, external anchors and attribution. Keep copied-code and license
  attribution in NOTICE. Avoid pack-side provenance and per-string hashes.
- For progress summaries, lead with what a reader can use or act on. Keep one
  outcome per row or bullet, name the main gap when it affects the reader, and
  link directly to the contract, evidence or next action. When updating an
  existing entry, replace superseded wording and cut repeated detail.
- Keep each AUDIT scope cell to 45 visible words, including link labels.
  Summarize playable scope and the main gap in one or two short sentences.
  Keep save-version histories, test inventories and implementation steps in
  their owning records. The coverage checker enforces the word limit.

## Map Ghidra findings to content packs

For each recovered game-logic slice:

1. Prove the native contract with the Ghidra workflow. Record binary identity,
   qualified functions/addresses, trigger, state changes, timing, strings and
   error paths in the Uplink architecture or a linked evidence record.
2. Separate simulation, presentation and native mechanisms.
   Put rules and world data in the pack's `src/game/`, migrated navigation,
   layout, timing and cue choices in `src/ui/`, and display text in catalogs.
   Keep platform access, decoding, storage and integrity in C++.
   Split mixed responsibilities before moving them. Explain temporary C++ game
   policy and remaining extraction work. Do not create a second active rule.
3. Map the evidence to stable pack/behavior IDs, script entry points, host
   operations/events, qualified string IDs and persistent-state schemas. Choose
   observable game boundaries; do not mirror every native function in Lua.
   For a UI-only slice, record the view or remaining C++ controller and
   catalog IDs. Rules emit semantic outcomes. Views decide how to present them.
4. Create game-rule instances through [ContentSet::activate](src/content/content_set.h).
   Defaults use the same public API as custom packs. Register replacements
   explicitly; never bypass lookup, patch globals or silently call a default
   rule after a custom-provider error.
5. Check default-pack behavior against the native contract and test custom
   replacement separately where the slice changes an extension point. Preserve
   numeric/RNG/order semantics in the default provider; label custom differences.
   Update the affected contract and its source mapping when they change.

Keep retail resource precedence separate from pack selection. Follow the
[save contract](docs/content/sessions.md#saves-and-compatibility) for state schemas
and references. Saved gameplay fingerprints are diagnostic. The active selection
owns live rules. Ghidra establishes native behavior, not the meaning of a new
modding API. Define that API explicitly from the recovered use case.

## Lua design and readability

Follow the [Lua module design guidance](docs/content/runtime.md#lua-module-design)
for new and migrated code. During review, trace one action from input through
its decision, effects and cleanup. Check that each rule has one owner and that
another instance cannot observe its private state. Keep unrelated formatting
out of the slice.

## C++ design and readability

- Follow local naming and layout. Use C++20, standard containers and RAII.
  Prefer values and unique ownership. Make the lifetime of a borrow clear.
  Keep temporary work local so failure and cancellation discard it together.
- Give each state transition one owner. Views request changes through checked
  session operations. Pass the data a view needs and retain only what must
  survive the call. Preserve snapshots needed for rollback or asynchronous work.
- Prefer composition. Use a small virtual interface when callers can treat
  implementations alike. Share a mechanism directly when only the inputs vary.
  Avoid parallel lists of types, speculative factories and global service locators.
- Keep typed requests typed across C++ boundaries. Group related inputs so
  callers cannot accidentally combine incompatible modes. Keep strings at
  catalog, script, storage and other protocol boundaries.
- Write one meaningful statement per line. Separate logical steps with blank
  lines and keep a guard next to the work it protects. Prefer named operations
  to nested ternaries and long callbacks with implicit captures. Preserve typed
  failures when adding context.
- During review, trace one operation from input through publication and cleanup.
  If adding a peer requires editing several unrelated switches or cleanup lists,
  look for a missing owner. Introduce an abstraction only for a concrete caller
  or repeated policy. Avoid unrelated formatting churn and compatibility
  frameworks for other engines.

## Code and content

- Keep platform and library details out of game rules. Expose narrow script
  operations with explicit inputs and outcomes. Scripts request state changes
  through validated C++ operations and use the session clock and RNG.
- Keep [views](docs/content/runtime.md#presentation-views) separate from gameplay
  behaviors. Use generic presentation primitives and checked game commands.
  Preserve timing, cancellation, catalog lookup and control lifetimes.
  A custom UI flow or changed clock increment alone does not
  prove moddable gameplay: the required recurring-rule/save/reload/UI check is
  defined in [script-boundary.md](docs/script-boundary.md#required-gameplay-acceptance).
- Maintain only the English catalog. Do not add bundled translations or public
  sample packs. Give player-visible text stable semantic IDs and named arguments.
  Keep resource paths, protocol values, save keys and button identities independent
  of display text. Preserve legacy bytes at external format boundaries; use
  UTF-8 for new text. Never advance a caption through partial UTF-8 bytes.
- Comments explain a non-obvious constraint or reason. Do not narrate code or
  paste reverse-engineering sessions into source. Use plain, concise prose in
  docs and commit messages. Keep diagnostics disabled by default and focused on
  failures or meaningful state changes. Avoid per-frame and entered-text logs.
- For [comment-ratchet files](tools/comment_baseline.json), keep code decisions
  in an ADR. Use the [delete-comment skill](.agents/skills/delete-comment/SKILL.md)
  when reviewing comments or shrinking legacy allowances.
- Keep the `hacker-elite` release at `0.1.0` during development. Bump it
  only when a release or an exact dependency needs a distinct pack version.
- Update `scriptRuntimeContract` when Lua, its numeric patches, binding semantics
  or the exposed VM surface change. Gameplay digests rely on that execution
  contract; do not use a per-pack digest as a resolved session identity.
- Preserve copyright/license notices and keep attribution in NOTICE. NOTICE is
  not a task log. Do not create source-comparison diaries. Keep retail
  executables, archives, captures and personal saves outside tracked files.

## Verification

Debug instrumentation follows [DEBUG_LOGGING.md](docs/DEBUG_LOGGING.md). Register
components centrally in src/debug/components.def and use HE_DEBUG with the typed
component enum. Prefer levels 1..3 and stable transitions over repeated polls.
Label candidates separately from committed outcomes. Do not log entered text,
credentials, message bodies, save payloads or real-time audio callbacks.
Log displayed dialog title/body once on publication, at v2 for normal messages
and v1 for errors through MessageBox::showError. Keep input fields and private
mail views out of these diagnostics; do not log caption reveal or redraws.

During development, test only on the local macOS host. Local build/install and
focused checks are sufficient for development slices and migration/tutorial
checkpoints. Do not run Windows/Linux tests, start test containers or VMs,
discover remote test hosts, or manually trigger hosted CI without a new
explicit user request. An authorized push can start the configured workflows.
Keep portable code and the existing cross-platform build/CI configuration. Missing other-OS,
architecture or hosted-CI results do not block
development or plan retirement. This supersedes older platform gates in plans
and evidence records. See [the decision](ARCHITECTURE.md#development-verification).

Follow [the test-selection policy](docs/TESTING.md). Before running checks, name
the changed contract, its owner and the selected commands. Build only the needed
targets. Broaden for changed shared contracts or an explicit acceptance
checkpoint, and state why. Stop when the selected checks pass; repeat only for
new changes, failures or unresolved questions. Fixture moves and documentation
edits do not require unrelated subsystem suites.

Useful tests cover
parsing, archive precedence, state transitions, callback lifetime, script
outcomes, save/load failure handling and catalog formatting. Do not test
trivial accessors or add tests that only repeat the implementation or prose.
Documentation-only slices need link, provenance and diff checks, not a dummy
test suite. Use synthetic fixtures in public tests; keep retail checks optional
and report them separately.

Inspect the complete diff, including new files. Report exact checks and their
limits: a build does not prove visual, audible or gameplay parity; a CI
configuration does not prove another OS passed.
An unresolved relevant failure keeps the slice incomplete.

## Finish and commit

The user authorizes commits and pushes for verified narrow slices. After
verification, stage only the slice's files, check the staged diff and commit.
Update durable contracts when they change and `docs/STATUS.md` when scope or
open acceptance changes. For delivered capability changes, update affected
[AUDIT.md](AUDIT.md) rows in the same slice, including newly usable partial scope.
Preserve the checklist scope. Reassess partial credit and run
`python3 tools/audit_coverage.py --write` to refresh the counts, strict
completion and estimated playable coverage.
Slices without capability changes need no audit edit.
Integrate the verified commit into the main checkout and push the integration
branch to its configured upstream. Check the outgoing commits before pushing
and verify that the remote branch contains the slice. Report the commit and
remote branch, or the blocker if the push cannot complete. Stop at that
checkpoint unless the user requested further slices. Keep failing or unfinished
work out of the commit and preserve existing history.

Use Conventional Commits for Git messages, for example
`feat(resources): mount REDSHIRT archives` or
`fix(ui): cancel callbacks when a screen closes`. Prefer one short subject.
Add a body only when it explains a reason or constraint the diff cannot show.
Code comments remain ordinary technical prose. Release tags and other
publication require a separate request.
