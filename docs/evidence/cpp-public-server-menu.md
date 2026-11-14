# C++ public-server menu

L1c2 moves onboarding.public-server-menu into
[PublicServerMenu](../../src/ui/public_server_menu.cpp). C++ selects fixed
catalog IDs, two concurrent movements and About/Membership destinations.
public-server-menu-v1 and its present/request_about/request_membership/
show_message hosts are retired. The same controller serves onboarding/Desktop.

## Native and source evidence

Read-only manager status/instances and exact MCP project/program queries verify
`/Users/alex/Uplink.gpr`, `/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base
0x08048000, 6710 functions, 33 memory blocks and analyzed=true. Program Information
and the disk binary agree on SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
PID 9614 holds `/Users/alex/Uplink.rep` databases. Doctor still reports a basename/
qualified-program mismatch; exact-path reads succeed. Fresh reads retain revision
1792877132011:770c9b27:3, unsaved=false. No annotation, repair or native execution.

| Re-read anchor | Contract used here |
| --- | --- |
| WorldGenerator::GenerateUplinkPublicAccessServer 0x08161640 | Page 1 has Uplink/Public server Main Menu. About Us opens 0; Register as an Agent opens 2. Both use security 10. All six title/subtitle/caption/tooltip strings match English catalog bytes. |
| MenuScreenInterface::Create 0x080a4830 | Accessible rows share normal/highlight/pressed art and label/icon destinations. Rows start together; durations accumulate trunc(1000/count), giving 500/1000 ms for two options. |
| Create disassembly 0x080a49d9–0x080a49fe | x87 control word selects truncation before FISTP; the decompiler's ROUND is not nearest rounding. |
| MenuScreenInterface::DrawMenuOption 0x080a5170 | MenuText/font 7 at x,y+20 without hover/press color changes or border. |
| MenuScreenInterface::ClickMenuScreenOption 0x080a5060 | Parses the control's next-page/computer identity and calls RunScreen. No movement-completion guard. |
| EclRegisterMovement 0x081788e0 / 0x08178870 | Type 1 movement retains control dimensions and delegates animation registration. |
| EclUpdateAllAnimations 0x08178a20 | Float-rate displacement, snap at equality and removal when the control disappears. At 0x08178da7–0x08178dc5, x displacement truncates before origin addition. |

For row i=0/1 the icon starts at -350,120+30i,16x16 and ends at 100,130+30i.
The label starts at -300,115+30i,300x32 and ends at 140,125+30i. Both start at
the supplied page time. The existing wrap-safe clock and float-rate arithmetic
are retained. [Earlier evidence](public-server-menu.md) records source keyboard
suppression, negative-origin draw suppression, opaque RGB state art and localized
layout. These adapters remain explicit; other computer menus/security filtering
and native world generation are outside this slice.

[Source comparison](../source-revisions/2026-11-07-cpp-public-server-menu.json)
confirms the six menu/layout/draw/dispatch/lifetime inputs are unchanged since
recovery. Source HEAD/status and all 153 captured hashes remain intact. No source
implementation is imported.

## Ownership and compatibility

PublicServerMenu uses CatalogSet without ContentSet, a selected provider or VM.
The six base-qualified public-server.title/menu.subtitle/about/about-tooltip/
register/register-tooltip IDs stay stable. Translation contributions preserve
gameplay identity. C++ fixes timing and destinations; icon/label actions do not
wait for movement. Enter/keypad Enter/Escape do nothing on this menu. The
standalone Return button remains the source extension to login.

Text, tooltips and all three decoded images prepare before row controls publish.
Frontend/Desktop prepare the view before replacing the previous page. Missing or
corrupt resources and unrenderable/missing text keep standalone feedback/Return;
embedded failure throws for checked destination rollback. Accepted shared CPU
images serve later entries without another resource mount. Cancel stops movement,
clears pending requests and removes owned controls. Embedded teardown preserves
foreign Return/dialog state and leaves Desktop's canvas to its owner.

The retired API no longer lets packs suppress the menu, redirect actions, change
arrival times or intercept them with a message. Old feature requirements and
replacements of the removed target reject. No distribution example existed.
Base 0.67.0/runtime org.hackerelite.lua-5.5.1.v67 leave 32 behaviors/modules; v66
identities reject unchanged without conversion or saved schema/wire changes.
General Desktop public-page routing and the membership provider retain their
owners. No game rule or economic effect is added by these menu actions.

## Checks and limits

[Menu checks](../../tests/public_server_menu.cpp) retain geometry, native strings,
concurrent/fractional/wrapped movement, bitmap state pixels, keyboard suppression,
icon/label destinations and cancellation. French catalog contributions preserve
timing/navigation and gameplay digest; pseudo-locale layout/drawing remain.
Missing catalog text, oversized labels, missing glyphs/tooltips and each missing/
corrupt image reject. Frontend failure preserves About/Return; reentry resets
movement/reveal. Embedded success/failure preserves shared controls/dialogs, and
cached images work without resources. Profile bytes remain untouched.

The app checks login without menu art and retired API startup rejection. These
contracts use synthetic fonts/images, including deliberately limited glyph
coverage. [historical slice log](../STATUS.md#historical-checks) records exact commands, results, installed
inputs and old-session rejection. Cocoa/Metal and dummy/software checks do not
prove native interactive/full-retail parity, physical input/audio or complete
localized journeys. Linux/GCC, Windows/MSVC and hosted CI are configured but
unexecuted for this slice. Recurring custom gameplay/save/reload remains open.
