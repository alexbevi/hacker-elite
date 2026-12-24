# Hardware inspection pane

This record covers Hardware inspection. [View Gateway](gateway-layout.md) opens a separate overlay.

## Native reference

Read-only Ghidra queries used the [Linux x86 reference](../../UPLINK-ARCHITECTURE.md#binary-and-resource-identities)
at saved revision `1792877132011:770c9b27:3` with no unsaved changes.
The local executable matched the recorded hash.
The native program was not run.

| Qualified anchor | Recovered contract |
| --- | --- |
| HUDInterface::HardwareClick 0x0806c490 | Releasing the selected Hardware button runs local screen none; otherwise selects screen 3. |
| LocalInterface::RunScreen 0x08079ad0 | Retires the current local screen, moves the HUD selector, creates hardware for screen 3. Selecting none plays close.wav. Screen 3 does not close an expanded map. |
| HWInterface::CreateHWInterface 0x0806cea0 | Returns if already visible. Creates GATEWAY, Hardware and HUD Upgrades headings, CPU/bandwidth/memory captions, devices, upgrades and View Gateway. Reads hardware once at creation. Devices use 1000 ms; other captions use the default duration. |
| Gateway::GetCPUSpeed 0x08113ee0 | Sums speeds of installed type-1 hardware. Missing catalog items assert. |
| Gateway::GetBandwidth 0x08113700 | Returns min(installed modem, selected definition bandwidth); missing definition asserts. |
| EclRegisterCaptionChange 0x08178780 | Calls the explicit-duration overload 0x08178710 with strlen(caption) * 50 ms. |
| text_draw 0x08054f10 | Clips to the control, wraps its caption, draws DefaultText at x+10/y+10 with 15-pixel line steps and no background fill. |
| HWInterface::MiniTitleDraw 0x0806d7a0 | TitleText, font 7, x+10/y+10. Its nominal 80-pixel width does not limit the text draw. |
| HWInterface::TitleClick 0x0806d820 / ShowGatewayClick 0x0806d7f0 | Title selects local none. View Gateway requests the separate HUD-owned GatewayInterface. |

The 1024x768 source geometry uses the already recovered local panel
725,187,296,480. Header is 728,190,289,15. Hardware mini-title is 768,227,80,20;
CPU/bandwidth/memory occupy 728,257/272/287,286,15. Devices occupy
728,317,286,240. HUD Upgrades at 748,477,80,20 is registered after the overlapping
devices body; upgrades occupy 728,497,286,60. View Gateway is 728,649,289,15.
The shared renderer paints in this order and leaves reference mini-titles
unclipped, including above/below their input bounds. English follows legacy
baselines and text clipping. Shaped text must fit its measured regions; arbitrary
translations and long custom captions are not
promised to fit these fixed panels.

Native devices begin with DEVICES and a newline; empty means None without a
trailing newline, otherwise each ordered label ends in a newline. Native upgrades
are fixed bitfield labels in bit order 1/2/4/8, or None plus newline. The migrated
source model already holds numeric CPU speeds and ordered UTF-8 security/upgrade
labels instead of native item identities/flags. This pane retains that adapter.
It does not synthesize bitfield identities, translate saved labels or implement
purchases. Default initial lists are empty. Nonempty saved labels remain verbatim.

## Standalone and pack mapping

The [Hardware form](../content/runtime.md#hardware-pane) sums CPU speeds,
caps bandwidth, formats saved labels, places controls and selects reveal
durations. It shares [framing and close behavior](../../packs/hacker-elite/src/ui/panes/inspection.lua)
with Status. The form receives a single snapshot. Reveals use UI time during
pause, retaining native ASCII timing and advancing Unicode by grapheme.

Desktop prefers the saved gateway definition and otherwise loads the mounted
catalog on first use. Missing definitions, invalid content or failed rendering
leave the accepted controls intact. A successful [layout transition](gateway-layout.md)
retires Hardware and hides the map. Opening Hardware over an existing layout
leaves that layout in place. Neither pane nor caption state is saved.

## Checks and acceptance boundary

The [Desktop scenario](../../tests/lua/scenarios/hardware.lua) checks totals,
caps, list order, empty captions, timing, paused reopening, replacement actions,
close gain and map transitions. The [adapter checks](../../tests/hardware.cpp)
cover snapshot and file integrity, metadata caching, malformed content,
cancellation, ownership loss, Unicode prefixes, list bounds and mini-title
rendering. The fixtures use synthetic data. They leave native visual and
audible comparison open.
