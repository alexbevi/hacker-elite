# Link permission and C++ Links view

L2b replaces the mixed desktop.links provider with game-owned world.link-policy
and C++ view behavior. [WorldLinkPolicy](../../src/game/world_link_policy.cpp)
selects permission; [GameSession](../../src/game/game_session.cpp) validates and
commits saved-list changes; [Links](../../src/ui/links.cpp) owns presentation and
navigation. [Two source paths](../source-revisions/2026-11-09-world-link-policy.json)
were compared read-only. No new ScummVM implementation was copied.

## Native reference

Read-only recovery on 2026-11-09 verifies /Users/alex/Uplink.gpr and exact program
/Linux/uplink.bin.x86, x86:LE:32:default/gcc, base 0x08048000, analyzed/idle and
6,710 functions. Imported and disk SHA-256 agree on
ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
Reads retain saved revision 1792877132011:770c9b27:3, unsaved false. Manager
status/instances identify Ghidra 12.2, MCP 7.0.0 and ready PID 9614. Doctor retains
its known basename/qualified-program mismatch; exact-path project, metadata,
options, analysis and function reads work. No Ghidra mutation/native execution.

| Qualified Linux anchor | Recovered contract |
| --- | --- |
| LinksScreenInterface::DeleteLinkClick 0x080a0c10 | Reject expanded map, resolve visible slot+baseoffset through filtered addresses, require an actually saved link and reject full InterNIC address 458.615.48.651. After removal, rebuild full list, reapply typed caption and restore prior row offset if the filter exists. |
| Agent::RemoveLink 0x080ff9c0 | Scan the saved list and remove the first equal address. Do not remove its world host or save/confirm here. |
| LinksScreenInterface::ApplyFilter 0x0809f080 | Preserve full-list order. Null copies all; gateway type 2 uses literal strstr on lowercase full names. Reset row offset, dirty rows, ensure filter/scroll controls and update scrollbar count. Other list types remain separate. |
| LowerCaseString 0x0804fee0 | Copy bytes and add 32 only to A..Z. No Unicode case folding or pattern expansion. |
| LinksScreenInterface::ShowLinkClick 0x080a05e0 | Reject expanded map. Cycle displayed/colour flags hidden -> normal -> coloured -> hidden, then update tooltip. |
| LinksScreenInterface::LinkClick 0x080a1300 | Reject expanded map, resolve filtered row, disconnect/reset current connection and dial its address. Standalone retains its existing prepared Desktop dialler consumer. |

[Earlier filter evidence](links-filter.md) records exact filter/scroll geometry,
Return/Filter callbacks, SetFullList order and separate row/thumb states.
[Initial Links evidence](links.md) records drawing, scaling and row lifetime.
This slice preserves the bounded scrollbar-notification adapter, per-view offset,
reference ASCII caption cap, full localized UTF-8 names and known-host integrity.
Native expired-host presentation, other list types, pixel/physical-input parity
and allocation/GPU failure injection remain outside this slice.

## Rule and validated operation

[Default Lua](../../packs/org.hackerelite.base/scripts/world_link_policy.lua)
denies only InterNIC. Target org.hackerelite.base:world.link-policy requires
world-link-policy-v1 and has null state_schema with exactly
can_remove(address:string) -> boolean. Input is a nonempty single line of at most
23 bytes, without NUL. No hosts, UI, catalogs, clock, RNG or storage are supplied.
Providers must derive permission from the address; VM locals are not persisted.
This API is an explicit extension, not a claim that native code has a modding API.

SessionOpening activates one selected WorldLinkPolicy for created/restored
sessions through ContentSet::activate. Checked publication transfers it to
GameSession. Reset/logoff or session replacement retires it; UI teardown does not.
Execution/type/budget failure or observed cancellation latches the rule without
fallback, including when a token is cleared later. Invalid caller strings reject
before execution without poisoning the rule. The VM owns its selected program.

GameSession::prepareLinkRemoval first checks booted ownership, saved index/address
and known host. Denial returns no candidate. Approval prepares original/remaining
ordered lists and the session revision without changing live state.
SessionLinkRemoval is move-only and borrows its session, which must outlive it.
Commit rechecks owner/revision/full original list/host/active policy, then swaps
once without reevaluating Lua. Failed commits consume their candidate. Moved-from,
foreign, stale, reset, cancelled or reused preparations cannot mutate links.
Ordinary save generation does not replace the session revision. No world host,
route, display state, RNG or date is changed by removal.

C++ Links preflights the candidate's filtered rows/text/captions before game commit.
Remaining publication uses swaps and bounded widget updates. It retains native
two-pass refresh, typed-versus-applied filter text, separate row/thumb offsets,
shrinking controls, editing/IME and map/modal/pause guards. Fixed display cycling
and connection intents are C++. UI-only failure preserves accepted rows/list and
does not cancel the game rule. Player-visible text keeps its catalog/producer
ownership; no new runtime strings are extracted here.

Base 0.95.0/runtime v95 retire desktop.links, desktop_links.lua, three exports,
five hosts and both UI feature flags. Add world.link-policy/world-link-policy-v1
and can_remove. All six providers are game rules/data. Catalogs, API 1 and saved
fields/schema/wire formats stay fixed; v94 sessions reject unchanged without
conversion. Translations preserve gameplay identity. [The pack guide](../CONTENT_PACKS.md#l2b-link-permission-and-c-links-view)
defines the current API. Old Links/filter provenance is retained under explicit
retired records; [new provenance](../../packs/org.hackerelite.base/provenance/world-link-policy.json)
maps permission to native evidence.

## Checks and limits

[Policy/core checks](../../tests/links.cpp) cover native/default protection, the
actual custom example, invalid input/feature/schema/signature/results/hosts/budget,
module failure and latched cancellation. Prepared removals cover denial, unchanged
preparation, exact ordered deletion, stale/full-list mismatch, moves, reuse,
foreign owners, reset and cancellation. A later policy failure invalidates an
uncommitted candidate. Custom deletion and selected protection survive ordinary
save/reload without a UI. This one-shot result does not satisfy L3's recurring
world-rule/state/RNG/order gate.

View checks retain geometry/painting, shared input, transient publication,
connection/display independence from removal policy, default/custom deletion,
no implicit storage writes, failure handling and scope teardown. Filter checks
retain strict literal/ASCII byte matching, full names before cap, Unicode input,
separate offsets, filtered saved identity, deletion/shrink order, translation
identity and actual failed-name preparation rollback. Obsolete custom UX/filter
VM tests are retired. [The driver](../../tests/links.py) also checks live startup
and old-feature/target rejection without profile/preferences writes.
PROGRESS.md records exact local/build/install/backend checks. No retail assets,
native runtime, physical input/IME, listening or cross-platform parity is claimed.
