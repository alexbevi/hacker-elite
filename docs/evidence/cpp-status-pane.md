# C++ Status pane

L1d10 retires the status UI Lua API. [StatusPane](../../src/ui/status_pane.cpp) owns
stored-index label mapping, displayed grade, the legal adapter, reveal and Close.
Text remains in base-qualified catalogs. [Source comparison](../source-revisions/2026-11-07-cpp-status-pane.json)
records read-only inputs; no new source code was imported.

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
| HUDInterface::StatusClick 0x0806c350 / LocalInterface::RunScreen 0x08079ad0 | Repeated selection closes; otherwise screen 7 replaces the local pane. Local none plays close.wav. Status leaves an expanded map open. |
| StatusInterface::Create 0x0807ed80 / Update 0x0807ebe0 | Entry snapshot of ratings, grade, convictions and awards. Update is a no-op. Grade is 17 minus the Uplink index. |
| Rating::GetUplinkRatingString 0x08166800 / GetNeuromancerRatingString 0x08166790 | Assert outside 0..16 / 0..10; directly index pointer/score records. |
| UPLINKRATING 0x0818fac0 / NEUROMANCERRATING 0x0818fb60 | Fresh table-byte and NUL-terminated string reads confirm all 28 labels/order against existing catalogs, including Veteren and TERMINAL. Score thresholds are outside this presentation slice. |
| StatusInterface::MiniTitleDraw 0x0807f550 / TitleClick 0x0807f5a0 | TitleText/font 7 headings without the nominal input clip; Close selects local none. |
| EclRegisterCaptionChange 0x08178780 / 0x08178710 | Default strlen * 50-ms duration delegates to the shared animation mechanism. |

The [prior record](status-pane.md) retains geometry, legal/award recovery and
stored-float caption instructions. Fresh Create reads still show conviction lookup
with None fallback and sixteen special-mission award branches. The standalone
SessionState has neither record nor award state, so initial legal None and no
awards remain source adapters. Rating progression and score thresholds are not
implemented or inferred from the display table.

## Standalone mapping

Fixed C++ arrays contain catalog IDs, rather than English display text. All 35
IDs, argument signatures and native English remain. Uplink 0..16 and Neuromancer
0..10 map directly; other indices fail before replacing the accepted pane. The
session model's wider validated integer range remains unchanged. Frozen catalog
lookup replaces retired behavior scope, allowing translation of labels, templates,
headings and tooltips without a UI provider.

Full targets, glyph/layout and tooltip preparation finish before controls
register. Every changed caption prefix prepares before any publish. Default ASCII
uses the shared stored-float timing: the first nominal 50-ms step appears at 51 ms.
New text reveals complete graphemes at the same rate. Captions advance on UI time
during game pause. Updates do not repoll the two stored indices.

Close checks live publication, registration ownership, shared modals and pending
intent. Failure freezes accepted captions, discards Close and reports once.
Cancellation removes only owned controls/dialogs and prevents late work. Desktop
retains navigation, map/layout/remote/dialler ownership and close audio. Transient
view/reveal state is unsaved. Geometry, native-style mini-titles and shared drawing
retain their existing source adapters.

The retired surface is desktop.status, scripts/desktop_status.lua,
desktop-status-v1, exports start/activate and hosts present/value/text/caption/
request_close. [Provenance](../../packs/org.hackerelite.base/provenance/status-pane.json)
retains every native string-address mapping. Base 0.84.0/runtime v84 version the
removal; v83 sessions require their previous installation and reject unchanged
here. Save schemas/wire versions and formatter styles stay fixed. Catalog-only
changes preserve current gameplay identity. Fifteen providers remain: four game
rules/data, nine pending C++ controllers/services and two mixed cases. No recurring
rule or provider-state acceptance is claimed.

## Verification boundary

[Status contracts](../../tests/status.cpp) retain all 28 labels/grades, range
failure, native float-rate boundaries, snapshot/no-op updates, paused reveal,
read-only session/files, local/map/layout/dialler handoff and cancellation. Real
title/tooltip/template/rating/legal glyph-preparation failures replace obsolete
VM cases and retain the prior pane. Frozen translation tests render combining
prefixes without changing gameplay identity. Fixed Close/modal, registration
loss, frozen failure captions and retired-API rejection check the C++ owner.

[The driver](../../tests/status.py) accepts an app path for startup/close and
storage-preserving retired-feature/target rejection. [PROGRESS](../../PROGRESS.md)
records actual local build, render drivers, install, prior-v83 compatibility and
static checks. Synthetic results do not establish native interactive/full-retail,
all-resolution/font/GL, physical input/IME, audible or whole-language parity.
Linux/GCC, Windows/MSVC and hosted jobs require separate execution.
