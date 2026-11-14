# C++ public-server membership

L1c3 moves onboarding.public-server-membership into
[PublicServerMembership](../../src/ui/public_server_membership.cpp). C++ selects
fixed catalog IDs, immediate presentation and Menu/Registration intents. The same
controller serves onboarding/Desktop. public-server-membership-v1 and its
present/request_menu/request_registration/show_message hosts are retired.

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
| WorldGenerator::GenerateUplinkPublicAccessServer 0x08161640 | Page 2 uses Uplink/Registration, immediate description, Cancel to 1 and Continue to 3. Return is configured to Continue; Escape is unset. All seven strings match English catalog bytes. The body reconstructs two strings around integer 3000, exactly 579 ASCII bytes. |
| DialogScreen::DialogScreen 0x0810e0b0 / SetReturnKeyButton 0x0810d830 | Return/Escape names start null; the setter owns a copy of the configured name. |
| DialogScreenInterface::Create 0x08097a80 | Type 2 registers the complete body with textbutton_draw and null mouse callbacks. Type 5 uses ordinary button drawing and NextPageClick/down/highlight callbacks. No body reveal animation. |
| DialogScreenInterface::ReturnKeyPressed 0x080985d0 | Resolves the configured widget/control and calls Button::MouseUp, without pointer-down or press-state changes. |
| DialogScreenInterface::EscapeKeyPressed 0x08098380 | No action with the unset Escape name. |
| DialogScreenInterface::NextPageClick 0x08098940 | Resolves next-page/computer identity and calls RunScreen. Standalone retains owned destination intents. |

Body bounds remain 100,110,380x270; Cancel is 160,380,100x20 and Continue is
270,380,100x20. Reference/Unicode text rendering retains its existing adapter.
The loan wording is descriptive here; this page does not establish financial
charges, game-state initialization or their scheduling.

[Source comparison](../source-revisions/2026-11-07-cpp-public-server-membership.json)
confirms the seven public-server/remote/controller/button inputs are unchanged
since recovery. Source HEAD/status and all 153 captured hashes remain intact.
No source implementation is imported. [Earlier evidence](public-server-membership.md)
records shared image lifetime, source post-dispatch registration handoff and the
standalone Return-button extension. Native world generation remains outside this
slice; registration and financial state retain their separate owners.

## Ownership and compatibility

PublicServerMembership takes CatalogSet without ContentSet, a provider or VM.
Seven fixed IDs remain qualified to the base namespace: public-server.title and
public-server.membership.subtitle/body/cancel/cancel-tooltip/continue/
continue-tooltip. Translations preserve gameplay identity and immediate text;
C++ owns Cancel/Menu and Continue/Registration. Return/keypad Enter still use
Continue's retained callback. Escape/foreign-window keys do nothing.

Text/tooltips prepare before page controls publish. Standalone preparation
failure keeps Return and common feedback; embedded failure throws for checked
rollback. Frontend keeps the menu/image bundle until the candidate prepares.
Cancel returns with accepted CPU images and fresh controls/movement, without
retail reads. Continue reaches the existing registration form after dispatch.
Desktop retains explicit unavailable-registration feedback. Cancel/destruction
clears pending intents and removes owned controls, preserving foreign overlays.
No public page now needs a script-event timestamp in Desktop.

The retired API no longer lets packs suppress/re-present membership or intercept/
redirect its actions. Old feature requirements and replacements of the removed
target reject. No distribution example existed. Base 0.68.0/runtime
org.hackerelite.lua-5.5.1.v68 leave 31 behaviors/modules; v67 identities reject
unchanged without conversion or saved schema/wire changes. General Desktop
public-page routing keeps its owner. No new game rule is added here.

## Checks and limits

[Membership checks](../../tests/public_server_membership.cpp) retain complete
immediate text/geometry, passive body, release-position actions, keyboard callback
identity/press state, Escape/foreign keys, pseudo layout, cancellation and profile
preservation. French catalog contributions preserve gameplay digest and C++
actions. Missing text, oversized layout, missing body/tooltip glyphs and retired
APIs reject. Embedded success/failure preserves foreign controls/dialogs.

Frontend checks retain failed-destination rollback, cached menu images, fresh
movement/reentry and bundle release on Return. Continue reaches registration
through actual pointer dispatch. [Desktop checks](../../tests/desktop_connection.cpp)
retain default unavailable-registration feedback, shared control/dialog lifetimes
and owned feedback teardown without a custom membership provider.

[historical slice log](../STATUS.md#historical-checks) records exact commands/results, installed inputs and
older-session rejection. Synthetic Cocoa/Metal and dummy/software contracts do
not prove native interactive/full-retail parity, physical input/audio or full
localized journeys. Linux/GCC, Windows/MSVC and hosted CI are configured but
unexecuted for this slice. Recurring custom gameplay/save/reload remains open.
