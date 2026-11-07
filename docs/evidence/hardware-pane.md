# Hardware inspection pane

Historical M12a1b API. [L1d8](cpp-hardware-pane.md) replaces the Lua controller
with C++ and preserves the native/source contracts below. View Gateway has a
separate implemented overlay; deferred-layout claims describe this older slice.

M12a1b adds the read-only local summary through a selected content provider.
[Source comparison](../source-revisions/2026-11-06-hardware-pane.json) records the
hardware implementation and consulted local/desktop/session/loop boundaries.
Hardware code, definitions and the shared Interface helper match the original
inventory. Later mail, mission, autosave and exit changes in consulted files are
excluded from this adaptation.

## Native reference

Read-only recovery on 2026-11-06 used `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base 0x08048000. Fresh metadata and
function reads identify the extracted Linux retail program, 6710 functions and
saved revision 1792877132011:770c9b27:3, unsaved false. Disk SHA-256 matches
ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
Manager status/instances and PID 9614's open Uplink.rep files identify the project.
Doctor retains its basename versus qualified-program mismatch; exact-path MCP
queries work. No native execution or annotations were performed.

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
| HWInterface::TitleClick 0x0806d820 / ShowGatewayClick 0x0806d7f0 | Title selects local none. View Gateway requests the separate HUD-owned GatewayInterface; its implementation is deferred here. |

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

[HardwarePane](../../src/ui/hardware_pane.h) activates
`org.hackerelite.base:desktop.hardware` through ContentSet, using the same public
API for base and replacement providers. Lua sums CPUs, caps modem bandwidth,
chooses empty/list presentation, line endings and caption rates. All new static
text and numeric/list patterns have qualified catalog IDs and translator context.
[Provenance](../../packs/org.hackerelite.base/provenance/hardware-pane.json) lists
the fourteen IDs; pending-layout feedback is authored. The [pack contract](../CONTENT_PACKS.md#implemented-m12a1b-hardware-inspection)
records hosts, phases, limits and replacement behavior.

C++ owns an entry snapshot, validation, formatting/layout, scoped controls and
CaptionReveal. The source loop services ButtonManager animation outside paused
Desktop polling; this pane likewise uses UI time even when game time is paused.
ASCII default timing remains exact. Unicode uses grapheme counts rather than
partial UTF-8 bytes. A candidate prepares all targets before registration. Each
animation update prepares every changed prefix/caption before publishing any.
Provider failure cancels once, preserves the accepted view, discards intents and
reports an error; it never calls a default rule. Activation may suppress an action.

Desktop lazily loads and retains one GatewayDefinitions catalog on first hardware
entry. It requires the exact selected definition and keeps that owner unchanged
for its lifetime. This defers the native World's eager load until its first
standalone consumer. Metadata failure preserves the old pane and follows existing
Desktop navigation failure handling. Pane replacement uses the same reversible
registration transaction as finance. Remote pages and pending diallers survive;
expansion retires the local pane. No transient pane/animation state is saved.

Default title/toolbar close routes through selected Desktop navigation and
publishes close.wav at quarter gain after success. View Gateway currently retains
the pane and shows explicit unavailable feedback. It does not fabricate an overlay
or remove the map. Layout, memory inspection and hardware mutation remain later
work. Base 0.48.0/runtime v48 version the new hosts and hardware selection. API 1,
Lua/numeric patches, session schema and wire versions stay fixed.

## Checks and acceptance boundary

[Hardware contracts](../../tests/hardware.cpp) exercise live Desktop selection,
aggregation/caps, source list ordering, native timing, paused UI animation,
modal gating, sibling retention, finance replacement, expanded-map transitions,
metadata failure and caching, custom presentation/suppression, phase/type/budget
errors, bounded lists, cancellation, stale ownership and unchanged saved state.
A pixel comparison checks the mini-title against direct large-font TitleText
drawing at the native baseline, using tiny input bounds to expose clipping.
The combining-mark translation check traverses each revealed UTF-8 prefix and
renders it, while retaining the base gameplay identity. The frontend driver also
opens hardware and reports the deferred layout action.

[PROGRESS.md](../../PROGRESS.md) records exact builds, focused checks and install
results. Fixtures are authored. Local SDL drivers are not an interactive retail
playthrough or proof of native pixels/audio. Retail data parsing was checked in
M12a1a; this slice does not claim a retail hardware screenshot comparison.
