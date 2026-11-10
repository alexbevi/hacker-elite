# Links filter and deletion ordering

Historical mixed API; [L2b](world-link-policy.md) separates game-owned permission
from C++ filtering/navigation and records current ownership.

Read-only recovery for M11b4b established the live consumer's contract.
M11b4b1 supplied editable-control replacement; M11b4b2 now implements the gateway
filter/editor/scrollbar consumer. Fresh exact-path reads rechecked the filter,
delete, lowercase and control-creation functions at the same saved revision.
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

## Standalone M11b4b2 mapping

The selected org.hackerelite.base:desktop.links instance owns activate, filter and
matches. filter stages apply_filter; matches receives full producer-localized
names and has no host authority. Default Lua uses bounded byte/sub loops for
ASCII-only lowercasing and literal substring comparison. It handles empty text
without a predicate scan. Lua find/gsub/pattern functions remain unavailable.
C++ owns identity, ordered iteration, viewport state, text preparation and shared
input/view lifetime. [The actual pack API](../CONTENT_PACKS.md#implemented-m11b4b2-links-filtering-and-scrolling)
defines phases, custom outcomes, catalog IDs and compatibility under base
0.47.0/runtime v47. [Provenance](../../packs/org.hackerelite.base/provenance/links-filter.json)
maps the new strings. The [live source comparison](../source-revisions/2026-11-05-links-filter-live.json)
retains the same read-only reference.

Links retains separate applied/typed text, full/filtered address lists, row offset
and thumb index. Each prepared row carries its saved index/address, rechecked at
action/request consumption. Filtering and two-stage deletion refresh preserve the
native order and the bounded scrollbar adapter's notification differences. Slots
alternate gradients using filtered position, including offset. Controls persist
below the threshold; another remote page retires the editor and all owned controls.

Desktop sends shared input once through Links. Scroll observation precedes shared
pointer dispatch; release outside the viewport still ends a grab. Window events
reach the editor even while input is blocked. Return applies without focus after
IME confirmation and is blocked while paused; pointer callbacks retain their
separate source path. Expanded-map handoff preserves the remote view and caption
but removes field focus; normal remote replacement retires its SDL input session.

Authored checks cover literal/ASCII matching before the 63-byte reference cap,
empty apply, delayed editing, retained valid thumb index, deletion clamping/offset
restoration, saved row identity, InterNIC protection, shrinking below threshold,
full-list storage and selected custom suppression/predicate/error paths. Desktop
checks exercise modal/pause/map/remote ownership through real SDL events. Shared
widget checks retain their independent drag/lifetime coverage.

These are standalone adapters: initial empty matching still validates known hosts,
localized names retain UTF-8, the generalized editor supports grapheme/IME input,
provider execution is bounded, and failures preserve the prior C++ row/list result.
Standalone adds no empty-list placeholder, host-creation or other-list-type API.
No filter, offset or VM-local state is added to persisted session fields.

The recovery establishes native branches and source differences. It does not
prove native interactive, pixel, Unicode, gameplay or other-platform parity. The
M11b4b1 input checks and M11b4b2 live checks exercise authored standalone fixtures;
they do not execute native Uplink. Allocation/GPU failure injection and other
platform runtimes remain unverified.
