# C++ public-server About

L1c1 moves onboarding.public-server-about into
[PublicServerAbout](../../src/ui/public_server_about.cpp). C++ selects fixed
catalog IDs, geometry, 2000-ms reveal and menu intent. The same controller serves
onboarding and Desktop. public-server-about-v1 and its present/request_menu/
show_message hosts are retired.

## Native and source evidence

Read-only MCP queries verify project Uplink and exact `/Linux/uplink.bin.x86`,
x86:LE:32:default/gcc, base 0x08048000, 6710 functions and 33 memory blocks.
Program Information reports analyzed=true and executable SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`, matching
the disk binary. PID 9614 holds `/Users/alex/Uplink.rep` databases. Manager
status/instances identify the live instance; doctor retains the known basename/
qualified-program mismatch. Exact-path MCP reads succeed.

| Re-read anchor | Contract used here |
| --- | --- |
| WorldGenerator::GenerateUplinkPublicAccessServer 0x08161640 | Builds Uplink/About us, exact body, OK and next page 1. Fresh extracted body equals the English catalog's 541 ASCII bytes. |
| MessageScreenInterface::Create 0x080a5400 | Passive title/subtitle and 400x245 body at 50,120; 2000-ms reveal. OK is width strlen(OK)*10+20, centered at x=320/y=370, hence 300,370,40,20. |
| MessageScreenInterface::ReturnKeyPressed 0x080a5890 | Immediately routes to next page 1; reveal completion is not a guard. |
| MessageScreenInterface::Click 0x080a59e0 | Parses next-page/computer identity and routes; standalone retains a stable owned menu intent. |
| RemoteInterfaceScreen::DrawMainTitle 0x080af550 / DrawSubTitle 0x080af4a0 | Existing clipping, MenuText/font 7 and DefaultText/font 6, baseline y+5+h/2. |

Reads retain revision 1792877132011:770c9b27:3, unsaved=false. No annotation,
repair or native execution is performed. [Source comparison](../source-revisions/2026-11-07-cpp-public-server-about.json)
confirms unchanged public-server/remote/controller inputs since earlier recovery.
Source HEAD/status and all 153 captured hashes remain intact; no source code is
imported. [Earlier evidence](public-server-about.md) records the source UI-only
handoff, deferred menu images and standalone Return extension. Native world
generation and a native save import are not added here.

## Ownership and compatibility

PublicServerAbout takes CatalogSet and fonts without ContentSet, a provider or
VM. The five public-server.title/about.subtitle/body/ok/ok-tooltip IDs stay
qualified to the base namespace. Catalog contributions can translate them and
preserve gameplay identity, while geometry, reveal duration and navigation stay
C++. Reference English retains its renderer; localized text keeps measured
Unicode layout, full-layout prefix baselines and whole-grapheme reveal.

OK, Return and keypad Enter request menu during reveal; Escape/foreign-window
keys do nothing. Standalone Return survives a text-preparation failure. Cancel/
destruction stops reveal, clears intents and removes only owned registrations.
Embedded About borrows Desktop's buttons/dialogs, adds no Return and does not
clear the canvas. Embedded preparation failure throws; checked Desktop/Frontend
preparation preserves the previous destination and model before publication.
Fixed failure feedback/logs replace provider diagnostics.

PublicServerControls now needs catalogs only. Menu/membership/bank callers change
only that argument. Its show method records dialog ownership only after successful
opening. Previously a rejected show could claim an unrelated visible box and
close it on teardown. The direct shared-modal test covers this corrected contract.
The remaining menu/membership and Desktop routing capabilities keep their owners;
this slice changes no economic rule or default navigation provider there.

The retired About API no longer lets packs suppress/late-present the page,
change timing, intercept OK or show a script message. Old capability requirements
and replacements of the removed target reject explicitly. No distribution example existed. Base 0.66.0/runtime
org.hackerelite.lua-5.5.1.v66 leave 33 behaviors/modules; v65 identities reject
unchanged without conversion or saved schema/wire changes.

## Checks and limits

[About checks](../../tests/public_server_about.cpp) retain geometry/captions,
blank/intermediate/full reveal, release-position OK, Return/keypad Enter, foreign
input, Escape, cancellation and post-update handoff. French catalog contributions
preserve gameplay identity, complete graphemes and C++ navigation. Layout/glyph/
tooltip/missing-text failures retain fixed feedback/Return. Embedded teardown
preserves foreign controls/modal state. Missing About text and failed/duplicate
loading handoffs retain loading and its Return without replaying queued input.

[Desktop connection checks](../../tests/desktop_connection.cpp) replace retired
About script-error cases with an unrenderable catalog, retaining failed-destination
rollback and control-conflict tests. Membership dialogs retain their current
provider checks. Other onboarding page fixtures still use their own providers.

[historical slice log](../STATUS.md#historical-checks) records commands/results, installation and
older-session rejection. Synthetic Cocoa/Metal and dummy/software checks do not prove
native interactive/full-retail parity. Linux/GCC, Windows/MSVC and hosted CI are
configured but unexecuted for this slice. Physical input/audio, full localized
journeys and recurring custom gameplay/save/reload acceptance remain open.
