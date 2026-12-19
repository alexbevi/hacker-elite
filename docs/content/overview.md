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
[Saves and compatibility](sessions.md#saves-and-compatibility) defines restore policy.

Provider-owned persistent state remains unsupported. The required bounded
[recurring gameplay acceptance](../evidence/recurring-interest.md) now passes locally
for native-backed loan interest and a custom cap through the same public API.
Canonical loan/deadline state survives session/process restarts, and existing
bank/mail UI displays the consequences. This does not support arbitrary stateful
providers or establish physical-input, audible or full native gameplay parity.

## Document ownership

[ARCHITECTURE.md](../../ARCHITECTURE.md) owns engine boundaries and library choices.
[UPLINK-ARCHITECTURE.md](../../UPLINK-ARCHITECTURE.md) owns native findings and their
implementation mappings. The [pack guide](../CONTENT_PACKS.md) indexes public
contracts. [STATUS](../STATUS.md) tracks open acceptance.

## Mapping recovered behavior into packs

Follow the [recovery checklist](../../AGENTS.md#map-ghidra-findings-to-content-packs).
Retain original text encoding and use sites alongside native evidence.
Document the public API in the owning contract and keep independent expectations
in `tests/fixtures`.
