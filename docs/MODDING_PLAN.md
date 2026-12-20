# Lua and mission authoring plan

Original missions can run alongside the base campaign through qualified
pack declarations. The [Desktop checks](TESTING.md#authored-mission-packs)
cover coexistence, save and restart, expiry, and a locale change. This plan
tracks the remaining authoring tools and engine simplifications. The
[mission plan](MISSIONS_PLAN.md) covers native gameplay.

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
| T1. Validate a mission pack | — | Extend the [pack probe](../tools/pack_probe.cpp) to check declared mission exports and catalog references before play. Test a valid pack, broken Lua, missing export and unknown key in `gameplay-pack-probe`. Report pack, mission and file. Distinguish static checks from executed callbacks. |
| T2. Report translation gaps | — | Extend the [catalog probe](../tools/catalog_probe.cpp) to list missing and fallback keys by namespace. In `catalog-selection` and `catalog-format`, check partial translations, named argument mismatches and unchanged selection behavior. |
| T4. Write the author walkthrough | T1, T2 | Link one short path from the [pack guide](CONTENT_PACKS.md). Recreate a test job using the documented files and commands, validate it, translate one message and reopen it after a save. Link to the tested fixture for the complete example. |

Retire the plan once the journey and author walkthrough pass and each
independent experiment has a recorded keep or stop decision. Keep lasting API
decisions in their domain contracts and remove resolved work from this page.
