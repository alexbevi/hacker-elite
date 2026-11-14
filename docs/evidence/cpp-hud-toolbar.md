# C++ Desktop toolbar, L1d2

## Native and source contract

Read-only checks on 2026-11-07 identify `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default, gcc, base 0x08048000 and 6,710 analyzed
functions. Project/open-program metadata, Program Information and PID 9614's
Uplink.rep handles agree. Imported and disk SHA-256 match:
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Fresh function reads report saved revision 1792877132011:770c9b27:3 and no unsaved
changes. Manager status/instances/doctor respond; doctor retains the known
basename/qualified-path mismatch while exact-path MCP reads succeed. No repair,
Ghidra mutation or native runtime execution is performed.

| Fresh native read | Adopted toolbar contract |
| --- | --- |
| HUDInterface::Create 0x0806b010 | Software at 3,height-70,53x53; hardware/memory/status/finance/sendmail register in that order at 60,height-42,24x24. Movement targets x60/87/114/141/168 over 200/300/400/500/600 ms. Catalog labels/tooltips and three bitmap stems retain their original mapping. |
| HUDInterface::HardwareClick / MemoryClick / StatusClick / FinanceClick / SendMailClick 0x0806c490 / 0x0806c3f0 / 0x0806c350 / 0x0806c2b0 / 0x0806c210 | Clicking the selected toolbar identity runs local screen zero; otherwise runs 3/6/7/9/11. |
| HUDInterface::SoftwareClick 0x0806c780 / SWInterface::ToggleSoftwareMenu 0x08080760 | Software toggles its independent launcher rather than selecting a local pane. Launcher categories, contents and audio retain their separate consumer. |
| HUDInterface::HighlightToolbarButton / UnHighlightToolbarButton 0x0806b8e0 / 0x0806b840 | Selected normal/highlight/click images map to original click/click/normal, then restore on unhighlight. |
| HUDInterface::ToolbarButtonDraw 0x0806c660 | Image-only draw with white color. |
| EclRegisterMovement / EclRegisterAnimation 0x08178870 / 0x08178450 | Capture source/target and stored binary32 rates. Native general animation normalizes a zero deadline; this toolbar uses fixed positive durations. |
| EclUpdateAllAnimations 0x08178a20 | Interpolate before the deadline, snap at equality or with animations disabled, then remove movement. |

Fresh movement assembly confirms multiplication by stored float at 0x08178da7,
truncation mode at 0x08178db1, conversion at 0x08178dba and origin addition at
0x08178dc3. The y path repeats this at 0x08178dd8/0x08178de2/0x08178deb/0x08178df4.
The prior [toolbar evidence](hud-toolbar.md) retains image RGBA/opaque-draw
recovery. Caller uint32 UI milliseconds, wrap/prestart half-range guarding and
lack of fractional-time parity remain explicit standalone adapter limits.

[The source comparison](../source-revisions/2026-11-07-cpp-hud-toolbar.json)
records unchanged HUD/header, animation and Desktop inputs. Source createToolbar
uses the same fixed stagger and selected-pane toggle; software delegates to its
launcher. Desktop supplies the separate destination consumers. No source
implementation is copied and no pane/game rule is migrated in this slice.

## Standalone ownership

HudToolbar now captures typed HudAction values in weak C++ callbacks. It requests
None for a selected local action, otherwise the clicked destination; Software
always requests its independent toggle. A shared modal blocks activation and a
pending request cannot be overwritten. The consumer prepares the destination
before acknowledging selection. That acknowledgement is a standalone ownership
API, not a recovered native screen interface.

Fixed movement retains the existing stored-float/truncated-displacement path,
rebasing before the first update, independent UI clock and disabled-animation
snap. Catalogs and all eighteen images prepare before control registration.
Image-only controls retain metadata captions, selected-state swapping, opaque
RGB and caller clipping. Frozen French/pseudo catalogs translate text without
changing routing or gameplay identity. Invalid tooltip preparation leaves
existing registrations and dialogs intact.

Cancellation discards pending intent and removes only owned control identities.
Weak callbacks and identity checks preserve replacement controls and unrelated
header/dialog registrations. The toolbar no longer creates dialogs or exposes
VM/provider-error methods. Desktop/pane/launcher consumers remain separate;
the component does not save, tick game time, consume RNG or open destinations.

desktop.toolbar, desktop-toolbar-v1 and duration/activate/navigate/show_message
retire under base 0.76.0/runtime v76. Twenty-three modules remain: four game
rules/data, seventeen pending C++ controllers/services and two mixed cases.
v75 sessions reject unchanged without conversion or save wire/schema change.
No game rule or persistent provider state is added.

## Verification boundary

[historical slice log](../STATUS.md#historical-checks) records build, focused tests, install/lifecycle and
old-session checks. Synthetic SDL events/pixels check the current C++ contract;
they do not establish native interactive/full-retail, physical input/IME/audio,
fractional-time, whole-language or other-platform parity. Recurring custom
gameplay/save/reload acceptance remains separate and open.
