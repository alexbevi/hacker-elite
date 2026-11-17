# Ownership and recovery

[All content contracts](../CONTENT_PACKS.md). Read only the affected domain.

## Shipped content

The project ships only the English catalog. Custom-provider packs used by tests
live under `tests/fixtures/rule-packs` and are not installed. Historical evidence
records retain the content and locales used at their recorded revisions.

Pack metadata keeps author, license and source attribution. Native findings and
text origins belong to [repository evidence](../evidence/README.md), not to a
pack-side ledger. Keep one focused native contract per behavior; public APIs
belong here, current ownership belongs in runtime-inventory.md, and Git retains
retired APIs and release bookkeeping. Preserve independent test inventories
without shipping them as content. Build staging copies only the manifest,
scripts and catalogs; installed packs also contain project license/notices.
No evidence files, test inventories or README history are installed.

## Ownership decision and current API

Lua packs own game rules/data, gameplay timing and semantic outcomes. C++ owns
UI/UX flow and functional mechanisms. Display text stays in catalogs. Rules can
select game-authored narrative content; C++ owns its presentation, navigation,
animation, focus and UI sound. The [current runtime inventory](../runtime-inventory.md)
lists active exports, host capabilities, state and test fixtures. The
[ownership decision](../script-boundary.md) records their required boundary.

Development verification follows the [local macOS policy](../../ARCHITECTURE.md#development-verification).
Windows/Linux and hosted execution are deferred unless explicitly requested;
they are not required to complete a pack-contract or migration slice.

The runtime inventory identifies current providers and features. C++ owns
presentation and navigation; add no UX Lua behavior or presentation host.
[Saves and compatibility](sessions.md#saves-and-compatibility) defines current restore policy.

For new Ghidra work, map game decisions to selected default/custom providers,
validated game operations and owned narrative/catalog IDs. Map UI flow to the
C++ controller and catalogs. Split mixed responsibilities so UI code does not
absorb game rules. Removing a UX behavior must preserve UI translation lookup,
retire its public hosts and version affected gameplay/save identity.

Provider-owned persistent state remains unsupported. The required bounded
[recurring gameplay acceptance](../evidence/recurring-interest.md) now passes locally
for native-backed loan interest and a custom cap through the same public API.
Canonical loan/deadline state survives session/process restarts, and existing
bank/mail UI displays the consequences. This does not support arbitrary stateful
providers or establish physical-input, audible or full native gameplay parity.

## Document ownership

[ARCHITECTURE.md](../../ARCHITECTURE.md) owns engine boundaries and library choices.
[UPLINK-ARCHITECTURE.md](../../UPLINK-ARCHITECTURE.md) owns native findings and their
implementation mappings. This file owns pack structure, selection, script APIs,
text ownership and compatibility. [The runtime inventory](../runtime-inventory.md)
identifies active providers and hosts; [STATUS](../STATUS.md) records remaining
acceptance and future work. Maintain current contracts in place; Git retains
retired APIs, release history and per-slice checks.
Keep native investigation details in focused evidence rather than copying them
here. Update the owning contract when behavior changes.

## Mapping recovered behavior into packs

For each Ghidra-backed slice, record the mapping in the Uplink architecture or
a linked `docs/evidence/` record:

| Record | Required detail |
| --- | --- |
| Native contract | Exact binary identity, qualified functions/addresses, trigger, branches, state reads/writes, timing, resource use and error paths. |
| Ownership | Policy in the default pack, mechanism/validation in C++, declarative data in the pack, display text in its catalogs. Explain temporary C++ policy. |
| Public identity | Pack ID, behavior/mission ID, script entry/module, host operations/events and persistent-state schema if applicable. |
| Text | Qualified string IDs, original use/encoding and named arguments. Keep resource paths and protocol constants separate. |
| Verification | Checks and revision, default-pack native comparison, extension checks, intentional differences and unresolved evidence. |

There need not be one Lua function per native function. Choose a complete
observable behavior with explicit inputs/outcomes. Preserve verified branch,
numeric, RNG and callback order in the default provider. Keep reference tests
able to identify that provider. Custom variants remain explicitly custom.
