# Links filter and deletion ordering

Fresh read-only recovery for M11b4b establishes the next live consumer's contract.
M11b4b1 implements its editable-control replacement prerequisite only. Live Links
still rejects lists at the filter/scroll threshold; no filter API is active yet.
[Source comparison](../source-revisions/2026-11-05-links-filter.json) identifies
Links, Desktop, ButtonManager and ScrollBar at the unchanged reference revision.

## Native identity

Project Uplink, `/Users/alex/Uplink.gpr`, exact program `/Linux/uplink.bin.x86`,
x86:LE:32:default/gcc, image base 0x08048000. Fresh metadata, Program Information
and disk hashing agree on SHA-256
ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
Analysis is idle with 6710 functions; saved decompiler revision is
1792877132011:770c9b27:3, unsaved false. Manager status/instances and PID 9614's
open Uplink.rep files identify the project. Doctor still reports a basename versus
qualified-program mismatch; exact-path MCP calls identify the program separately.
No native execution or annotation changes occurred.

## Recovered Linux contract

| Qualified anchor | Observed behavior |
| --- | --- |
| LinksScreenInterface::ApplyFilter 0x0809f080 | Rebuild the filtered addresses in full-list order. Null pattern copies every address. Otherwise lowercase the pattern and full host name; gateway type 2 uses literal strstr. Type 3 uses a prefix comparison and is outside the gateway slice. Match names before their display cap, without address matching or wildcard expansion. Reset baseoffset to zero, dirty row controls, ensure scroll/filter controls, then set the scrollbar count. Count clamping can notify and overwrite the row offset. |
| LowerCaseString 0x0804fee0 | Fold only bytes A through Z by adding 32. Other bytes remain unchanged. This is not Unicode case folding. |
| LinksScreenInterface::ReturnKeyPressed 0x0809f610 | Return false without a filter field. Otherwise apply its caption, translating empty to null, and return true regardless of focus. |
| LinksScreenInterface::FilterClick 0x080a01f0 | Apply the current filter-field caption, translating empty to null. Editing alone is not this callback. |
| LinksScreenInterface::FilterDraw 0x080a02d0 | Draw the editable text button, then add an unconditional white border. |
| LinksScreenInterface::SetFullList 0x0809f780 | Clear/rebuild full and filtered lists from the supplied addresses, then ApplyFilter(null). The no-argument overload 0x0809f670 copies the filtered list into the full list before applying null. |
| LinksScreenInterface::DeleteLinkClick 0x080a0c10 | Reject the expanded-map case. Resolve visible slot plus baseoffset through the filtered list; protect InterNIC 458.615.48.651. Remove only the saved address. Retain old offset, SetFullList from the new saved list, then apply the current typed caption. If the filter field exists, restore the old offset after filtering, even if the thumb index clamped. Without the field, apply null without restoring offset. |
| LinksScreenInterface::CreateScrollBarAndFilter 0x0809eb90 | Create at full count >= row capacity and keep controls after later shrink. For 768px gateway: capacity 33; scrollbar 650,145,15,495; filter button 15,645,135,15; editable field 155,645,510,15. IP header is 15,125,135,15; location header 155,125,493,15; corner 650,125,15,15. Gateway type 2 has no filter Close button. |

A non-null pattern requires World::GetVLocation to find each host; a missing host
reaches the native abort path. Address copies guard a 24-byte destination and
terminate at byte 23. Standalone already rejects unknown/duplicate hosts and
unbounded addresses before publishing Links; retain that validation boundary.

The two offsets are separate state. A filter resets rows to zero while a still-valid
thumb index can remain nonzero. Deletion can restore an offset beyond the new
last full page. Do not normalize either condition without recording a deliberate
behavior change. The [scrollbar record](scroll-bar.md) documents native versus
source setter notifications, including the bounded adapter chosen in M11b4a.

Native captions and tooltips recovered at the control use sites are:

| Control | Caption | Tooltip |
| --- | --- | --- |
| Filter button | Filter | Click here to apply the filter |
| Editable field | Empty initially | Enter filter pattern here |
| IP header | IP Address | Shows the IP address of the location |
| Location header | Location name | Shows the computer name at that location |

These are evidence strings for future catalog extraction. This slice adds no
second runtime copy of them.

## Source adapters and implementation boundary

ScummVM Links uses a per-instance offset, ordered full/filtered address arrays,
Common lowercase/contains, the bounded ScrollBar adapter and the same two-filter
then offset-restore sequence after deletion. Its drawing alternates gradients
using visible slot plus offset. Its guard also requires more than two row slots.
Desktop forwards events to the remote scrollbar before its pause check; Return
reaches the remote only after that check. The live SDL consumer must establish
its own editing, modal, pause and dispatch order rather than assume all keyboard
and pointer paths have the same gate.

The recovered callbacks mutate their lists directly. Standalone candidate
publication through ButtonManager::Replacement is a C++ ownership decision.
M11b4b1 snapshots both ordered registries before detaching anything and validates
outgoing identities first. Rollback restores the registries; commit keeps candidate
roles. Shared input owns text/IME/SDL lifetime; retire the old editor after preparation
succeeds and before the replacement acquires focus. attach restores controls only;
reattached editable roles require explicit makeEditable registration.

For M11b4b2, extend the selected `org.hackerelite.base:desktop.links` behavior
through ContentSet::activate. Default Lua should own the recovered filter predicate
and apply policy, with catalogs owning display text. C++ should retain address
identity, viewport state, validated host access, text preparation and atomic row/
control publication. Specify the actual exports, host phases, catalog IDs and
custom replacement checks in CONTENT_PACKS when implemented. Preserve the saved
index/address mapping after filtering; a visible row number is not a saved index.
Do not change save fields merely to store transient filter text or scroll state.

The recovery establishes native branches and source differences. It does not
prove native interactive, pixel, Unicode, gameplay or other-platform parity. The
M11b4b1 input checks exercise the standalone ownership mechanism with authored
fixtures; they do not test a live filter or a custom filter provider.
