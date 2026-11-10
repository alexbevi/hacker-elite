# Prepared initial gateway Links

Historical mixed API; [L2b](world-link-policy.md) separates game-owned permission
from C++ filtering/navigation and records current ownership.

M11a3b supplies native gateway type-2 saved rows below the filter/scroll threshold.
Selected Lua owns protected deletion, display cycling and quick-connect intents.
The component awaits real desktop composition and a dialler consumer.

## Native identity

Read-only project /Users/alex/Uplink.gpr, program /Linux/uplink.bin.x86,
x86:LE:32:default, gcc, image base 0x08048000; 6,710 analyzed functions.
Imported and freshly hashed on-disk SHA-256:
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Manager status/instances/doctor and PID 9614 project handles were checked. Doctor
retains its basename-versus-exact-program mismatch; exact MCP project/program
metadata establish the selection. Program Information reports Analyzed true.
Reads use saved revision 1792877132011:770c9b27:3, unsaved false. No Ghidra mutation
or native runtime execution was performed.

| Native anchor | Linux address | Adopted contract |
| --- | --- | --- |
| WorldGenerator::GenerateLocalMachine / LinksScreen constructor | 0x081557a0 / 0x0810f3b0 | Gateway page 0, type 2, Close target -1 and headings. |
| LinksScreenInterface::Create / NumLinksOnScreen | 0x0809f8e0 / 0x0809e890 | All row/delete/show slots, capacity (height-265)/15, row width GetScaledYPosition(375). |
| CreateScrollBarAndFilter | 0x0809eb90 | Native controls start at count >= capacity; absent for the initial five links. This threshold is the current explicit unsupported boundary. |
| SetFullList overloads | 0x0809f670 / 0x0809f780 | Owned address copies in order and fresh empty filter. |
| LinkDraw / LinkMouseDown / LinkMouseMove | 0x080a0e20 / 0x080a0410 / 0x080a0360 | Clear reserved slots, alternating gradient, address/name columns, highlight-only border and valid-row pointer feedback. |
| ShowLinkDraw / ShowLinkClick / ShowLinkMouseMove / UpdateTooltip | 0x080a0740 / 0x080a05e0 / 0x080a0510 / 0x080a04c0 | Hidden/normal/coloured icons, blank active target, cycle and immediate tooltip update. |
| DeleteLinkClick / Agent::RemoveLink | 0x080a0c10 / 0x080ff9c0 | Protect InterNIC 458.615.48.651; remove only the saved address; refresh ordering, no confirmation/save. |
| LinkClick | 0x080a1300 | Expanded-map guard; native disconnect/reset and dialler. Only an intent is implemented here. |
| EclDrawButton | 0x08179350 | Press has priority: highlighted=false, pressed=true; pressed rows omit the hover border. |
| GetScaledYPosition | 0x080520e0 | Integer multiplied by stored binary32 height scale with extended precision until truncation. |

GetScaledYPosition disassembly uses FILD at 0x080520e9, FMUL float at 0x080520ec,
control-word AH=0x0c at 0x080520f6 and FISTP at 0x080520ff. The standalone adapter
retains the existing long-double convention around the stored float height/480.
At 768px height: 33 slots, row width 600; rows (30,145+15*i), 600x14; delete icons
(15,145+15*i), 13x13; display icons (634,145+15*i), 13x13. At 480px: 14 slots,
width 375. Alternate floating-point behavior across all resolutions is unverified.

Native rows draw address at x+10/name at x+120, baseline y+10. Even rows use
DarkPanelA/B opposed corners, odd rows reverse them. Row hover alone draws
PanelHighlightBorder; press has priority and removes that border. Dispatch
disassembly sets [ESP+8]=1 at 0x081793a3 and [ESP+4]=0 at 0x081793ab before
Button::Draw. A merely highlighted row gets [ESP+8]=0 at 0x08179420 and
[ESP+4]=1 at 0x08179428. Reserved row controls
have no pointer feedback, while reserved delete/show slots retain ordinary press/
hover but no action. Native names use a 64-byte buffer and assert on sources longer
than 63 bytes before forcing termination. The standalone reference ASCII cap follows
the source's safe bounded rendering; localized names retain complete UTF-8. Missing
hosts use an expired-link caption natively; current standalone records require
known references, so expired-host presentation remains unsupported.

## Standalone ownership and content

[Links](../../src/ui/links.h) borrows stable GameSession and shared controls,
dialogs, fonts/content. Preparation preflights selected VM, captions/tooltips,
names, nine close/link/add images and all registration conflicts. Candidate rows
can draw but cannot act. Scalar-only start() binds the publication revision after
destination preflight and successful publication. Live actions and consumed
requests recheck revision, agent/gateway and clicked index/address. Stale rows
cannot remove a different address after compaction. RNG/storage generation changes
are independent; reset or successful republication retires old views/requests.

The [three-path comparison](../source-revisions/2026-11-04-links.json) records
reference-only links.* and remote.cpp inspection. Standalone TIFF/image/font/
gradient/control/dialog/session services are reused; no full RemoteInterface,
Desktop, scrollbar, Common, audio or save backend is copied. The view copies
textures, restores clip/blend state and clears reserved slots. English ASCII names
retain the native cap and unclipped baseline. Localized names shape complete UTF-8,
clip horizontally and retain vertical ink; resolved text never enters save data.
Titles/tooltips are catalog-owned. Host names retain the saved SessionText
producer's authority, independently of the Links action provider.

Selected desktop.links exports activate(action,address,display)->nil. Scoped
request_connect/remove/set_display/show_message hosts stage one effect. Silence
suppresses; errors discard all staged effects and disable the provider without
fallback. Removal preflights the resulting rows before changing the live saved
list; host/routes/codes/display remain unchanged. Display changes only the clicked
host's flag after validating 0..2 and preparing feedback. Default Lua owns InterNIC
protection and modulo-three cycling; a custom rule may intentionally differ.
Neither mutation saves implicitly. Existing session fields carry explicit saves.

Only the initial page class with count < capacity is supported. Threshold-sized
lists reject before registration instead of truncating or silently omitting native
filter/scroll controls. Other list types/store-link pages, filtering/scrollbar and
expired hosts remain later navigation work. Expanded-map presence blocks actions;
shared modals block pointer input. Quick-connect is an index/address-bearing intent,
not a route mutation; the future desktop must provide a real prepared dialler or
explicit unavailable feedback. No frontend desktop success is claimed here.

Base 0.28.0/runtime v28 add desktop-links-v1. Preceding v27 gameplay records reject
unchanged; API 1, wire formats and dependency/toolchain pins remain fixed.
See [pack contract](../CONTENT_PACKS.md#implemented-m11a3b-initial-links) and
[provenance](../../packs/org.hackerelite.base/provenance/links.json).

## Verification boundary

Public tests use authored icons/fonts and temporary profiles. They check geometry,
row/icon pixels, hover versus press, reserved slots, candidate isolation, default
protected deletion/display cycling, selected replacement/suppression/failure,
scoped mutations, explicit save round-trip, modal/cancellation ownership and
publication freshness. A catalog-only long combining-name contribution exercises
localization without changing gameplay identity. Exact build/install/backend
results are recorded in [PROGRESS.md](../../PROGRESS.md).

Native OpenGL/font parity, full language coverage, scrolling/filtering, actual
connection/navigation, desktop entry, audio and gameplay remain unverified or
pending. Configured CI does not establish Linux/Windows execution.
