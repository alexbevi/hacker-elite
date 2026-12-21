# Link permission, lookup and C++ Links view

[WorldLinkPolicy](../../src/game/world_link_policy.cpp) selects permission;
[GameSession](../../src/game/game_session.cpp) validates and commits saved-list
changes; [Links](../../src/ui/links.cpp) owns presentation and navigation.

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
conversion. Translations preserve gameplay identity. [The pack guide](../content/tutorial.md#l2b-link-permission-and-c-links-view)
defines the current API. Old Links/filter provenance is retained under explicit
retired records; [new provenance](content-origins.json)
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
No retail assets,
native runtime, physical input/IME, listening or cross-platform parity is claimed.

## IP lookup and link grants

Read-only recovery on 2026-11-20 reused project /Users/alex/Uplink.gpr, exact
program /Linux/uplink.bin.x86, x86:LE:32:default/gcc, base 0x08048000 and imported
SHA-256 ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
Revision 1792877132011:770c9b27:4 remained saved, with no database mutations.
These are native control-flow findings, not a retail execution comparison.

| Qualified function | Address | Recovered contract |
| --- | --- | --- |
| IPLookup::IPLookup | 0x080c6730 / 0x080c6760 | Initial phase 0. |
| IPLookup::GoClick | 0x080c6790 | Set phase to 1 only from 0; otherwise set 0. No lookup here. |
| IPLookup::Tick | 0x080c6440 | Visible and phase 1: read current display, strip at LF, exact World lookup, display name or IP Not found, grant a found link, set phase 2 and time(NULL). Phase 2 resets to Enter IP/phase 0 only when saved time + 5 < time(NULL). Units/version are not consulted. |
| StripCarriageReturns | 0x08050820 | Copy bytes before the first LF, byte 10. CR, spaces and case remain. |
| World::GetVLocation / BTree<VLocation*>::LookupTree | 0x08170700 / 0x080f7060 | Resolve the canonical address by strcmp. No IP syntax, running-computer, targetability or connection test. |
| Agent::HasLink / GiveLink | 0x080ffa40 / 0x08100cf0 | Exact saved-list membership; prepend only a missing address, then mark its canonical location displayed. Added Player links refresh a gateway Links screen through SetFullList and ApplyFilter(null). |
| VLocation::SetDisplayed | 0x0816f680 | Set displayed byte only; the separate colour flag remains. |
| LinksScreenInterface::SetFullList(LList*) / ApplyFilter | 0x0809f780 / 0x0809f080 | Replace the full ordered list; null filter copies all and resets base offset to zero. |
| IPLookup::IsInterfaceVisible / RemoveInterface | 0x080c5dc0 / 0x080c5ff0 | Visibility is the display registration; removal deletes the three controls without removing the task. |
| IPLookup::CreateInterface / ShowInterface | 0x080c6190 / 0x080c5e50 | Create the editable display at Enter IP; bring all three controls forward on show. |
| IPLookup::CloseClick / DisplayDraw | 0x080c67d0 / 0x080c6800 | Remove the task / draw alternating grey corners, text and hovered/pressed border. |

At 1024x768 the Go rectangle is (305,444,20,15), display (325,444,185,14),
and Close (510,445,13,13). Resources are software/go.tif and the three close
bitmaps. Tooltips are Perform the lookup, Type your IP here and Close the IP
Lookup program. Display corners alternate grey 0.6/0.4 starting high at top-left,
alpha 0.85. The display remains editable in every phase. Hiding pauses Tick;
showing an overdue result lets its next tick reset it. Go in result phase cancels
that reset while retaining the displayed text. Pending evaluation uses the latest
field value, not the earlier Go-click text.

The [C++ contract](../content/tutorial.md#ip-lookup-and-discovered-links) maps this
to IpLookupTask/IpLookupWindow and ip-lookup.ui.* catalogs. No UI Lua provider is
introduced. Link grants are validated canonical-location/list operations; lookup
has no game charge, RNG or world-time step. Private world/caption preparation and
complete-world/task/input guards precede accepted publication. C++ maps separate
native display/colour flags to the existing 0/1/2 display modes, preserving 2.
It uses the existing monotonic UI clock in whole seconds and whole-grapheme
caption reveal, rather than native UTC adjustments or partial UTF-8 bytes.

ip-lookup-contract covers exact/suffixed/space/LF/CR input, duplicate and coloured
links, latest pending text, Go cancellation, hidden/recreated views, strict
whole-second reset, stale/failed publication, diagnostics and saved reopening.
The generated trace journey now discovers four relays and an origin absent from
saved Links, reaches their rendered log pages and retains additions through
accepted/queued/paid restarts. It also checks that lookup Enter/input leaves an
underlying UserID form unchanged. Shared input and catalog checks cover retained
editing and English loading. Synthetic assets do not establish retail pixels,
physical typing, IME or audible parity.

## IP Probe reports

Read-only Ghidra inspection of `/Linux/uplink.bin.x86` found the installed
dispatch at `0x080dbd50`. The reads span revisions `1792877132011:0c9fe5fc:41`
through `1792877132011:0c9fe5fc:47` of the Linux reference above.
`IPProbe::CreateInterface` (`0x080c6d80`) supplies an editable address,
Go and Close. Its visibility check (`0x080c69b0`) looks for the input
control. Close (`0x080c7790`) removes the task.

Go (`0x080c76c0`) starts work from idle with a deadline one wall-clock
second ahead. In working and result phases Go returns the task to idle.
An admitted, visible Tick (`0x080c7030`) completes at or after the deadline.
It reads the text then, truncates at the first LF via `0x08050820`, and
does an exact virtual world location lookup. An unknown location changes
the field to a failure caption without sending mail. A known location
is expected to have a computer. The result retains the successful address
field and uses the computer's address and name in the message.
`VLocation::GetComputer` (`0x0816fd00`) resolves a type-9 dial-up location
to its type-`0x40` LAN computer.

The report visits the computer's occupied security slots in stored order.
Version 1 writes the type name. Version 2 also writes its numeric level.
Version 3 adds a bypass indication if set and reports enabled or disabled
independently. `Message::Send` (`0x08163620`) stamps the current world date
and delivers immediately to the Player. The result phase resets the field
on the first visible admitted Tick strictly later than five wall-clock
seconds after completion. This is static evidence from the game binary.
