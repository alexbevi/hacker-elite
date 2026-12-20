# Lua and mission authoring plan

**Start with M1.** The goal is to add original missions alongside the base
campaign without replacing shared rules. The [mission plan](MISSIONS_PLAN.md)
covers native gameplay. This plan covers the authoring interface. Proposed
features below become contracts only when implemented in the
[pack guide](CONTENT_PACKS.md).

## Acceptance

Enable the base game and two independent synthetic packs. Both use the same
local mission name and the same employer. One requests a file. The other
requires two reports before a deadline. Give them different text and rewards.

- From a new session, use the existing board, mission pane, mail and Finance
  views to accept both jobs, make partial progress, save, restart and finish.
  A wrong report earns nothing. Each success pays once. A base job still works.
- Compare a continuous run with a restart and with reversed pack arguments.
  For a fixed seed and inputs, match offer order, instance IDs, state, RNG,
  deadlines, mail and balances. Switch the translation on restart without
  changing the gameplay result. Exercise expiry in a separate branch.
- As the final authoring check, add the second pack using only its manifest,
  Lua and catalogs. Require no edits to the engine, base pack or first pack,
  no copied base provider and no test-only injection of a mission or mailbox.

Keep [fixture packs](../tests/fixtures/rule-packs/) in tests, outside the install.
Use existing world contacts and file mechanisms first. Defer custom screens,
new network services and general event subscriptions until a job needs them.

## How to take a slice

Each row is one independently verifiable commit. The **After** column names
prerequisites. A dash means the work can start now. Keep each intermediate
check green using the smallest synthetic world that exercises its boundary.
Keep incomplete paths behind test fixtures until a job can be completed.
Only the final journey requires the whole path.

Follow [test selection](TESTING.md) on local macOS. Use
`python3 tools/check.py NAME` for a named existing check. Extend it with the
case in the row or register a focused case when the owner is new. Use
[ownership](script-boundary.md) for activation, persistence and failure rules.
Check native changes against the [evidence index](../UPLINK-ARCHITECTURE.md).
Record new authoring choices in their owning contracts. Bump
`scriptRuntimeContract` for exposed VM or binding changes. Test errors without
fallback and keep failed work out of the published world and save.

## Mission contributions

[Board initialization](content/missions.md#mission-board-data-and-visibility)
currently shares a provider with visibility and admission. The
[survey fixture](../tests/incoming_mail.py#L55) replaces the campaign reply
handler. Keep explicit replacement for changing policy. Give additional jobs
their own identities and route work to the owner of the accepted assignment.

| Slice | After | Change and acceptance |
| --- | --- | --- |
| M1. Establish the baseline | — | Make the [survey scenario](../tests/incoming_mail.cpp#L33) independently runnable in `incoming-mail-contract`. Retain its prepared mailbox and global replacement as explicit fixture inputs. Check reload, refusal and the 413-credit award. |
| M2. Discover contributions | M1 | In [ContentSet](../src/content/content_set.cpp), resolve declared mission entries by pack ID and local name. In `behavior-selection`, reverse two packs, reject duplicate local definitions and unknown entry points, and retain competing-replacement errors. Verify the gameplay digest covers contributions. |
| M3. Save identity | M2 | In [session storage](content/sessions.md#saves-and-compatibility), associate the qualified definition with the engine-assigned instance ID. Round-trip two instances of one definition in `session-record-contract`. Old jobs retain their existing IDs and meaning. Never derive identity from captions or reuse a global campaign objective number. |
| M4. Handle missing definitions | M3 | Load a save with a required mission pack absent or incompatible. In `session-opening-contract`, require a diagnostic naming the unresolved definition, unchanged files and a successful retry after restoring the pack. A changed fingerprint alone must not block load. |
| M5. Add one offer | M3 | Use a selected contributor to append one file job at a defined new-game boundary after base offers. Check stable order, capacity rollback and no regeneration on reload in `mission-board-contract`. With no contributions, match the base offers, RNG and schedule. |
| M6. Accept the offer | M5 | Through [board admission](../src/game/mission_board.cpp), apply existing visibility and acceptance rules. In `mission-board-page-contract`, verify denial leaves the offer intact and acceptance moves its identity, links and text to the mission pane exactly once. |
| M7. Dispatch a claim | M6 | Route an existing Mission Reply claim by instance to the selected mission evaluator. In `session-mail-contract`, distinguish two jobs at one address, leave an unrelated submission to ordinary routing and preserve base campaign handling. No reward yet. |
| M8. Settle one job | M4, M7 | Reuse the checked reward and mail operations. In `incoming-mail-contract`, deliver the requested file, pay once, reopen and retry. A provider error after staging payment must leave the claim, RNG, balance and notices intact. |
| M9. Store progress | M3 | Add bounded per-instance state to the [session record](../src/game/session_state.h). Start with an integer counter. In `session-record-contract`, round-trip distinct values for two instances and reject invalid or oversized data. Reuse the campaign value checks where applicable. |
| M10. Require two reports | M8, M9 | Expose the counter to its owning Lua callback. In `incoming-mail-contract`, advance one instance, reload and pay only on its second valid report. A failed callback discards its writes. Use a variant of the first pack for this check. |
| M11. Schedule expiry | M10 | Let Lua choose a deadline through the [world scheduler](../src/game/world_schedule.cpp). In a focused scheduler case, cross the deadline with and without a restart. Verify equal-time ordering and one expiry. A completed job cannot expire again. Check base expiry with `mission-expiry-contract`. |
| M12. Abandon a job | M11 | Use the existing abandonment path. In `mission-pane-contract`, abandon one of two jobs, reload and advance past its deadline. No orphan callback, reward or loss of the other job's progress. |
| M13. Prove coexistence | M12, T3 | Add the second pack and register the [acceptance journey](#acceptance). Run each pack alone, both together and the base-only control. Compare the two-pack runs to each other and check the base control for regressions. Keep any engine fix in a preceding focused slice. |

## Simplify the engine independently

These experiments can run alongside the mission work. Keep a change only if
it removes a concrete burden without weakening validation. Avoid a bulk rewrite.

| Slice | After | Change and acceptance |
| --- | --- | --- |
| B1. Bind one query | — | Move repetitive signature checks and primitive conversion from [loan terms](../src/game/bank_loan_terms.cpp) into a small typed binding over `ContentSet::activate`. Keep rate bounds in banking. Check default and custom APR, invalid signatures, cancellation and errors with `bank-account-contract` and `behavior-selection`. |
| B2. Test reuse | B1 | Try the same binding on board visibility without changing the other exports. Run `mission-board-contract`. Compare both callers and total supporting code before expanding. Stop if the helper needs domain switches or obscures failure ownership. |
| S1. Save a bounded value | — | Extend [pack-owned campaign state](content/sessions.md#pack-owned-campaign-state) for a bounded address or string. In `session-record-contract`, round-trip old integers and new values, check owner isolation, type mismatches and size limits. Add other types only for a concrete consumer. |
| S2. Remove manual address packing | S1 | Update the [Jury scene](../packs/org.hackerelite.base/scripts/plot_scene.lua) and [reply](../packs/org.hackerelite.base/scripts/plot_delivery_reply.lua) together. Read an old four-chunk save and a new capture. Verify the same target, evidence and settlement in [the Jury cases](../tests/session_startup.cpp#L2429) of `campaign-startup-contract`. Keep legacy decoding at the compatibility boundary. |
| E1. Publish a release outcome | — | Carry a semantic Revelation release from the selected gameplay operation through checked publication. In `desktop-world-contract`, discard rejected proposals, distinguish two insertions at the same deadline and avoid replay on restore. Keep one task-launch path. |
| E2. Consume the outcome | E1 | Remove [Desktop's provider and scene checks](../src/app/desktop.cpp#L159) when the outcome drives the task and cue. In `console-page-contract`, verify base and opted-in custom releases, a silent unrelated scene and no duplicate launch after reload. C++ retains timing and audio. |
| D1. Separate data from price policy | — | Use the [discount fixture](../tests/software_market_page.py#L100) to pilot a price rule independent of product declaration. Require a small Lua discount without copying the catalog or purchase logic. In `software-market-page-contract`, match displayed price, debit and restored inventory, including legacy providers. Keep declarative data in the pack. |

## Compatibility and author tools

| Slice | After | Change and acceptance |
| --- | --- | --- |
| C1. Audit one API family | — | Trace [mission generation](../src/game/mission_generation.cpp) feature versions to shipped providers, fixtures, documented support and save readers. Identify a retained version and any retirement candidate with source references. Unknown external use remains an explicit risk. No removals. |
| C2. Simplify one version check | C1 | Consolidate repeated version checks for that family. Exercise oldest supported, current, missing and conflicting declarations in `gameplay-pack-contract` and `mission-generation-contract`. Preserve supported combinations and the distinction between scripting API versions, pack releases, runtime fingerprints and save formats. Retire a version separately only after deciding its support policy and testing affected saves. |
| T1. Validate a mission pack | M2 | Extend the [pack probe](../tools/pack_probe.cpp) to check declared mission exports and catalog references before play. Test a valid pack, broken Lua, missing export and unknown key in `gameplay-pack-probe`. Report pack, mission and file. Distinguish static checks from executed callbacks. |
| T2. Report translation gaps | — | Extend the [catalog probe](../tools/catalog_probe.cpp) to list missing and fallback keys by namespace. In `catalog-selection` and `catalog-format`, check partial translations, named argument mismatches and unchanged selection behavior. |
| T3. Test translated play | M8 | In `mission-journey-contract`, change locale between acceptance and reply. Check expanded text in the board and mail views, fallback and a successful claim. Preserve native wording-dependent cases. New mission routing uses IDs. |
| T4. Write the author walkthrough | M13, T1, T2 | Link one short path from the [pack guide](CONTENT_PACKS.md). Recreate a test job using the documented files and commands, validate it, translate one message and reopen it after a save. Link to the tested fixture for the complete example. |

Retire the plan once the journey and author walkthrough pass and each
independent experiment has a recorded keep or stop decision. Keep lasting API
decisions in their domain contracts and remove resolved work from this page.
