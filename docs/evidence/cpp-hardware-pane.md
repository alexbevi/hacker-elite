# C++ Hardware pane

L1d8 retires the hardware UI Lua API. [HardwarePane](../../src/ui/hardware_pane.cpp)
owns the fixed summary, reveal and Close/View Gateway intents. Text remains in
base-qualified catalogs. Hardware/world decisions keep separate owners.
[Source comparison](../source-revisions/2026-11-07-cpp-hardware-pane.json) records
read-only inputs; no new source code was imported.

## Native reference

Read-only recovery on 2026-11-07 verified `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base 0x08048000, 6710 functions,
analyzed and idle. Disk and imported SHA-256 match
ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
Fresh function reads report saved revision 1792877132011:770c9b27:3, unsaved false.
Manager status/instances identify Ghidra 12.2, MCP 7.0.0 and PID 9614. Doctor still
reports the known basename/qualified-program mismatch; exact-path queries work.
No program edits or native execution were performed.

| Qualified anchor | Recovered contract |
| --- | --- |
| HUDInterface::HardwareClick 0x0806c490 / LocalInterface::RunScreen 0x08079ad0 | Repeated selected hardware closes; otherwise screen 3 replaces the local pane. Screen none plays close.wav. Hardware leaves an expanded map open. |
| HWInterface::CreateHWInterface 0x0806cea0 | Reads the gateway once; fixed headings, three numeric captions, devices/upgrades and View Gateway. Devices use 1000 ms; other captions use the default rate. |
| Gateway::GetCPUSpeed 0x08113ee0 | Sums installed type-1 item speeds; missing catalog entries assert. |
| Gateway::GetBandwidth 0x08113700 | Minimum of installed modem and selected definition bandwidth; missing definition asserts. |
| EclRegisterCaptionChange 0x08178780 / 0x08178710 | Default strlen * 50 ms; explicit duration registers the existing caption animation. |
| text_draw 0x08054f10 / HWInterface::MiniTitleDraw 0x0806d7a0 | Body clips/wraps DefaultText at x+10/y+10 with 15-pixel steps. Mini-titles use TitleText/font 7 without the nominal 80-pixel clip. |
| HWInterface::TitleClick 0x0806d820 / ShowGatewayClick 0x0806d7f0 | Close selects local none; View Gateway requests the distinct HUD GatewayInterface owner. |

Devices begin with `DEVICES\n`; empty devices append `None` with no trailing
newline. Each nonempty ordered device ends in a newline. Native upgrades use bit
order 1/2/4/8 with a newline per label, or `None\n`. The source model stores numeric
CPU speeds and ordered UTF-8 security/upgrade labels. This slice preserves that
adapter and snapshot, without recovering item identities, translating saved labels
or implementing purchases. English ASCII duration stays exact; new text reveals
complete graphemes at the same rate. UI time advances while gameplay is paused.

## Standalone mapping

The [prior evidence](hardware-pane.md) retains geometry and original migration
provenance. Panel bounds, order, clipping and the overlapping devices/upgrades
regions retain their rendering mechanisms. All fourteen catalog IDs remain;
the two historical unavailable-layout IDs are unused. No display literal, catalog
key or gameplay rule is added. Base-qualified CatalogSet lookup replaces behavior
scope, so translation packs can format titles, empty labels and numeric/list
patterns after the behavior is gone.

Full target, glyph and tooltip preparation finishes before registration. Changed
caption prefixes all prepare before any publish. Actions check the live session,
cancellation, registered controls, shared modals and pending intent. Failure clears
intents, stops captions, retains the accepted view and reports once. Cancellation
removes only owned controls/dialogs. A replaced control is never removed by the
stale owner. Definition metadata remains lazy and immutable per Desktop; missing
or malformed metadata preserves the old pane.

Desktop retains separate navigation, selector, pane/map/sibling publication and
close audio. View Gateway is a fixed intent to that consumer, rather than an
embedded layout or alternate navigation rule. Remote/pending dialler ownership
and expanded-map behavior are unchanged. Transient captions/pane state are unsaved.

The retired surface is desktop.hardware, scripts/desktop_hardware.lua,
desktop-hardware-v1, exports start/activate and hosts present/value/cpu/item/text/
stat/list/request. Base 0.82.0/runtime v82 version the removal; v81 sessions require
their previous installation and reject unchanged here. Save schemas and wire
versions are fixed. Catalog-only changes preserve current gameplay identity.
Seventeen providers remain: four rules/data, eleven pending C++ UI/services and
two mixed cases. This is no recurring custom gameplay or provider-state acceptance.

## Verification boundary

[Hardware contracts](../../tests/hardware.cpp) retain totals/caps, ordered/empty
labels, entry snapshots, duration boundary, paused animation, sibling/modal/layout/
finance/map handoff, immutable/malformed/missing metadata, bounded lists and
unchanged session/storage checks. Translation tests render combining-grapheme
prefixes with unchanged gameplay identity. Full-target/tooltip failures preserve
the prior pane; ownership loss reports once and prevents late publication/intents.
Fixed intents are one-shot and do not replace pending requests. Cancellation
preserves foreign controls. Mini-title pixel comparison remains against the direct
native-style large-font baseline, rather than a native screenshot.

[The driver](../../tests/hardware.py) also checks rejected retired features/targets
and accepts an app path for startup/close and storage-preserving rejection.
[historical slice log](../STATUS.md#historical-checks) records exact local build, driver, install, prior-v81
compatibility and static checks. Synthetic SDL results do not establish native
interactive/full-retail, full GL/font/resolution, physical input/IME, audible or
whole-language parity. Linux/GCC, Windows/MSVC and hosted jobs require separate
execution; previous platform checks do not validate this version.
