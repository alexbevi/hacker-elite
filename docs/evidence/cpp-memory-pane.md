# C++ Memory pane

L1d9 retires the memory UI Lua API. [MemoryPane](../../src/ui/memory_pane.cpp) owns
slot/group lookup, numeric/file captions, first/last outlines, hover and Close.
Text remains in base-qualified catalogs. [Source comparison](../source-revisions/2026-11-07-cpp-memory-pane.json)
records read-only inputs; no new source code was imported.

T9c1 adds [native bank targeting](file-copier.md#t9c1-bank-placement-2026-11-12)
to row releases. C++ forwards the displayed absolute slot and file identity to
the selected task, preflights a proposed destination page, then accepts the page
with checked bank publication. Lua File Copier rules choose the game outcome.
Local sources, paused placement and metadata persistence are implemented; mail
targets remain separate. The L1d9 scope described below is historical.

## Native reference

Read-only recovery on 2026-11-07 verified `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base 0x08048000, 6710 functions,
analyzed and idle. Disk and imported SHA-256 match
ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
Fresh function reads report saved revision 1792877132011:770c9b27:3, unsaved false.
Manager status/instances identify Ghidra 12.2, MCP 7.0.0 and PID 9614. Doctor retains
the known basename/qualified-program mismatch; exact-path queries work. No program
edits or native execution were performed.

| Qualified anchor | Recovered contract |
| --- | --- |
| HUDInterface::MemoryClick 0x0806c3f0 / LocalInterface::RunScreen 0x08079ad0 | Repeated selection closes; otherwise screen 6 replaces the local pane. Screen none plays close.wav. Memory leaves an expanded map open. |
| MemoryInterface::Create 0x0807ac30 | Fixed title, capacity, ten-pixel rows and scrollbar, using retained baseoffset. |
| MemoryInterface::Update 0x0807a720 | Updates capacity; native row/scroll invalidation follows NumDataFiles changes. |
| MemoryInterface::ScrollChange 0x0807a990 / Remove 0x0807aad0 | Changes baseoffset; removal retires pane/scroll controls and retains presentation globals. |
| MemoryInterface::MemoryBlockDraw 0x0807b2a0 | Padded slot numbers, type gradient and group outline. Adjacent slots determine actual first/last boundaries; only the first has title/version. Outside capacity, only capacity*5 has the special caption. |
| MemoryInterface::MemoryBlockHighlight 0x0807afa0 | Selects the hovered slot's file group, or none, and dirties that visible group. |
| MemoryInterface::TitleClick 0x0807b8b0 | Selects local none. |
| DataBank::GetDataIndex 0x081125c0 / GetData 0x08112640 | Invalid/unoccupied slots return -1/null. |
| MemoryInterface::MemoryBlockClick 0x0807af10 / TaskManager::SetProgramTarget 0x080dbce0 | Passes bank/button/absolute slot to TaskManager. TaskManager records the target and dispatches a waiting task separately. Task behavior is outside this pane slice. |

The [prior record](memory-pane.md) retains geometry, color/alpha, baseline and
original migration details. A scrolled continuation has no repeated top edge or
caption. Native data/program/other types and special task highlights are distinct.
The source model has only validated nonoverlapping SessionSoftware intervals and
raw UTF-8 titles, presented as program type 2. This slice retains empty/program
palettes and removes unused custom-only palette preparation. Other native file
types/catalog identities and row task targeting remain unsupported.

Native versions use v%1.1f and a five-byte buffer. The source model accepts versions
up to 1000; that adapter, the existing one-decimal half-even formatter and padded
minimum-three-digit slot numbers remain. Cached gradients retain the .125-pixel
phase and alpha 217; shared caption opacity resets each draw. These are source
raster adapters, with no new native GPU pixel claim.

## Standalone mapping

All ten catalog IDs and argument signatures remain. Frozen base-qualified lookup
replaces behavior scope, allowing translation without a UI provider. Title,
tooltip, full-page and required-image preparation finish before registration.
Refresh prepares all rows/capacity before publishing. Failed refresh restores the
accepted snapshot, page, offset and scrollbar; it reports once on current UI time
and blocks later actions. Fixed hover/Close check publication, registration,
shared modals and pending Close. Cancellation removes only owned controls/dialogs.

Desktop retains navigation, offset/group across local panes, map/layout/remote/
dialler ownership and close audio. Offset/group live for one Desktop, rather than
the broader native globals. Transient view state is unsaved. Inventory polling
pauses with gameplay while scrolling/hover stay live; release/focus loss still
ends a grab beneath a shared modal. Refresh compares all capacity/software fields,
retaining the source adapter beyond native file-count invalidation. Row releases
remain inert and do not mutate or save gameplay.

The retired surface is desktop.memory, scripts/desktop_memory.lua,
desktop-memory-v1, exports start/refresh/activate and all twelve query/presentation/
action hosts. [Provenance](../../packs/org.hackerelite.base/provenance/memory-pane.json)
lists those hosts and retained IDs. Base 0.83.0/runtime v83 version the removal;
v82 records require their previous installation and reject unchanged here. Save
schemas/wire versions and number-format styles remain fixed. Catalog-only changes
preserve current gameplay identity. Sixteen providers remain: four game rules/data,
ten pending C++ controllers/services and two mixed cases. No recurring rule or
provider-state acceptance is claimed.

## Verification boundary

[Memory contracts](../../tests/memory.cpp) retain geometry, group/continuation
pixels, direct caption alpha/baseline comparison, version rounding, scroll state
restoration, paused polling/input, modal release, sibling/map/layout/dialler
handoff, bounded inventory, capacity*5 text, required-image failure and cancellation.
A catalog-only fixture hides labels for the independent direct-font comparison.
Real glyph-preparation failures check prior-pane retention, scroll/page/thumb
rollback and current-time poll feedback. Translation checks retain frozen catalogs
and gameplay identity. Fixed Close/modal, registration loss and retired API
rejection replace obsolete custom VM cases.

[The driver](../../tests/memory.py) accepts an app path for startup/close and
storage-preserving retired-feature/target rejection. [PROGRESS](../../PROGRESS.md)
records actual local build, render drivers, install, prior-v82 compatibility and
static checks. Synthetic results do not establish native interactive/full-retail,
all-resolution/font/GL, physical input/IME, audible or whole-language parity.
Linux/GCC, Windows/MSVC and hosted jobs require separate execution.
