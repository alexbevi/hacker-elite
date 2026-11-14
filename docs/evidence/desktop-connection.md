# Live map connection and public-server pages

M11b3b2 wires selected map Connect through the gameplay keypad to gateway Links
or the public server. The route used for completion is the current live route.
Quick-link/account connection and native world side effects remain separate work.

## Native identity and source

Fresh read-only Ghidra reads identify Uplink, /Users/alex/Uplink.gpr, exact program
/Linux/uplink.bin.x86, x86:LE:32:default/gcc, base 0x08048000, 6,710 analyzed
functions and idle analysis. Imported options and disk bytes identify SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d` at
/Users/alex/Downloads/gog_uplink_hacker_elite_2.0.0.4-extracted/data/noarch/game/uplink.bin.x86.
Reads use saved revision 1792877132011:770c9b27:3, unsaved false. Manager status,
instances and doctor were checked. Doctor retains the known basename/qualified
program mismatch; exact MCP metadata identifies the open program. No native
execution, annotations or binary changes were made.

The source remains clean at 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e.
[Eight reference hashes](../source-revisions/2026-11-05-desktop-connection.json)
identify Desktop, world_map, public_server and phone_dialler bytes, preserving the
initial inventory. Existing migrated notices remain. Shared-service ownership,
transactions, script hosts and public tests are standalone code.

| Qualified Linux anchor | Address | Recovered contract |
| --- | --- | --- |
| WorldMapInterface::ConnectClick | 0x08086ed0 | Disconnected expanded map collapses silently and dials the route target at (100,100), mode 3. |
| WorldMapInterface::AfterPhoneDialler | 0x08086e80 | Ignore the callback number, call Connection::Connect on the live route and RunNewLocation. |
| Connection::Connect / Connected | 0x08120520 / 0x0811ffa0 | Assign remote host from GetTarget. Connected compares physical and remote addresses. Native also updates timestamp, logs, trace/security/LAN and plot state, outside the supported model. |
| RemoteInterface::RunNewLocation / Create / RunScreen | 0x080aed20 / 0x080aea40 / 0x080ae120 | Retire the old page, reset remote metadata, create page 0 and collapse expanded mode on remote changes. Availability/private-computer restrictions are not represented. |
| WorldGenerator::GenerateUplinkPublicAccessServer | 0x08161640 | Fixed 234.773.0.666 address, About page 0 -> Menu 1 -> Membership 2. Other registration/security pages are outside this gameplay slice. |
| MessageScreenInterface::Create / ReturnKeyPressed | 0x080a5400 / 0x080a5890 | About geometry and 2000-ms reveal; immediate acknowledgement to declared next page. |
| MenuScreenInterface::Create | 0x080a4830 | Two accessible rows, 500/1000-ms movement and shared icon/text actions. |
| DialogScreenInterface::ReturnKeyPressed | 0x080985d0 | Call the configured Membership Continue widget's MouseUp. |
| PhoneDialler::DialNumber / UpdateSpecial / UpdateDisplay | 0x0807d460 / 0x0807cfa0 / 0x0807cc60 | Zero time boundary, >109-ms cadence, skipped bytes, one digit per update and continuation before removal. |
| App::Update / Game::IsRunning | 0x0804dad0 / 0x0805a590 | Game update precedes the gameplay dialler; positive speed gates it. |
| idle / EclUpdateAllAnimations | 0x08050d10 / 0x08178a20 | UI animations run before App::Update, independently of simulation pause. |

The earlier [dialler](desktop-dialler.md) and public-server
[About](public-server-about.md), [Menu](public-server-menu.md) and
[Membership](public-server-membership.md) records retain their geometry/numeric
contracts. Source buttons.update runs before Desktop.update; source Desktop gates
Return behind pause. The standalone therefore continues public reveal/movement on
UI time while pausing dial progression and Return; mouse actions remain available.

Source Desktop::checkDestination admits localhost and the known public server,
rejecting unsupported endpoints before collapsing/replacing the keypad. Intermediate
hosts remain valid route hops. Completion checks again: route reset returns to
localhost despite the dialled prefix; an unsupported new last hop retains the old
remote page, route and map mode with explicit unavailable feedback. This is a
standalone/source capability boundary, not native Error 404 or connection success.
Source PublicServerRemoteInterface omits onboarding Return and reports registration
unavailable rather than creating a second agent. These boundary strings are authored
implementation text, not newly recovered retail strings.

## Policy and publication

The existing selected desktop.navigation start/request exports stay unchanged.
Opt-in desktop-connection-v1 adds destination, dial_map, connect_route and show_public.
C++ reports supported capability as gateway, public-server or unavailable. Default
Lua decides whether to dial, which root page to request (Links/About), subsequent
public page navigation, and the two unavailable messages. A custom provider may
suppress/redirect a request, choose another supported public root, suppress completion
or start another dial. The same hosts validate its effects; errors never select a
base fallback. The keypad remains a separate selected desktop.dialler owner.

A typed successful request precedes dial installation. The source route is rechecked;
compact assets/registrations and the selected keypad prepare through a reversible
scope. Success collapses expanded mode without a close cue and preserves the old
remote and planned/saved routes. Successful replacement retires the previous keypad
before publishing the new owner. Preparation can keep the old owner alive until the
candidate is ready; a navigation failure cancels pending dialling and requires a
new Desktop, rather than allowing an uncertain later callback.

Desktop updates the keypad after other UI work, only progresses it at positive
speed, and forwards its accepted commands through existing frontend playback.
The combined navigation/map/dialler drain is bounded by three 64-command queues.
Completion rechecks control ownership, then invokes navigation even beneath a
Desktop-owned dialog. Only that completion scope permits connect_route. It clones/
validates current state, prepares the immediate HUD/compact caption and destination
page, and rechecks route/session publication before setting connected. All fallible
page/provider/registration preparation precedes that model change. The original
page survives failures; failed dial/completion never repairs a route or fabricates
success. The completed keypad retires after routing. A custom redial's new owner
survives the preceding completion and waits for a later update.

Public pages reuse their existing selected onboarding.public-server-* providers,
text, geometry, animations and images. Embedded providers require transient state,
desktop-public-server-v1 and a successful initial present effect. PublicServerControls
borrows Desktop's manager/dialogs; standalone wrappers still own them and retain
onboarding Return. Scoped registrations include offscreen menu controls. Embedded
views do not clear the canvas, dispatch shared input twice or update/draw shared
overlays. Page-owned dialogs retire with the page; unrelated Desktop dialogs survive
remote replacement. Menu CPU images are retained after the first accepted menu.
This lazy load differs from source Desktop's eager image preparation.

Header/caption publication does not advance the clock again. Agent, generation/
revision, date, speed, RNG, live hop order and savedRoute retain their owners. No
new session field, persisted dial state, wire format or immediate write is added.
Base 0.42.0/runtime org.hackerelite.lua-5.5.1.v42 record new hosts and embedded binding
semantics; API 1, Lua/numeric patches and dependencies remain. Prior gameplay
identities reject read-only; catalog-only edits remain compatible.

## Checks and limits

Authored end-to-end checks begin disconnected and plan the route through ordinary
map clicks. They cover public connection, gateway completion, pause/resume, native
cadence/cues, immediate HUD, preserved dialog/map pixels, public navigation, early/
paused Return and disconnection back to Links. Pending-route reset, unsupported
start/completion and valid/invalid replacement use separate cases. Custom requests,
completion roots/suppression/redial, provider/feature/scope/result/budget errors,
foreign controls and failed public preparation check the extension contract. A
pending Desktop is destroyed before another agent runs; page-owned/shared dialog
lifetimes are checked separately. Existing standalone public-page tests remain.

The real Frontend test observes an authored digit WAV through SDL dummy postmix,
with native quarter sample gain and saved effects master gain. Failed logoff retains
its pending keypad; successful retry retires it. This proves local delivery through
the shared consumer, not physical listening. Installed application smoke checks and
built harnesses using installed ICU/base are reported separately in [historical slice log](../STATUS.md#historical-checks).

Native access logs, connection timestamps, trace/security/LAN/plot effects and
remote metadata/restrictions lack a standalone world model. Quick-link/account
connection remains pending. Allocation/GPU failure after accepted publication is
not fault-injected or a rollback guarantee. Synthetic checks do not establish native
execution, exact font/GL/fractional-clock/RNG/save parity or other-platform acceptance.
