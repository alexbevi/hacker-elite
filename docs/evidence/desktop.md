# Desktop entry, completion and logoff

M11a3c/M9c2c connect boot to a composed Desktop through a checked save. Default
remote entry preserves Started -> Setup -> Links. Booted login restoration is a
separate M7c3b slice; current login still rejects those records unchanged.

## Native identity and scope

Read-only project /Users/alex/Uplink.gpr, program /Linux/uplink.bin.x86,
x86:LE:32:default, gcc, image base 0x08048000; 6,710 analyzed functions.
Imported and freshly hashed on-disk SHA-256:
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Reads use saved revision 1792877132011:770c9b27:3, unsaved false. Manager status,
instances, exact metadata and PID 9614 project handles establish the connection.
Doctor retains the known basename/program mismatch. No Ghidra mutation or native
runtime execution was performed.

| Native anchor | Linux address | Recovered contract |
| --- | --- | --- |
| ScriptLibrary::Script42 | 0x0805fd80 | Remove boot/check rows, ensure local HUD, clear firsttime and run local-machine page 6. |
| HUDInterface::Create | 0x0806b010 | Map first, animated software/toolbar, header/date/location/speeds, then passive Svb CPU controls. |
| HUDInterface::Update | 0x0806a710 | Refresh date/location, reconcile mail before mission rows, then service map/software/CPU. Upgrade branches remain excluded. |
| Interface::Update | 0x08062ef0 | Local before remote before task updates. |
| Game::Update | 0x0805ab80 | Positive-speed world/view/interface work; native autosave branch observed but excluded. |
| WorldGenerator::GenerateLocalMachine | 0x081557a0 | Generated pages 3 Login, 6 Started and 7 Setup define text, geometry and next-page/script values. |
| DialogScreenInterface::NextPageClick | 0x08098940 | Parse retained next-page/computer identity and route unless page is -1. |
| DialogScreenInterface::ScriptButtonClick | 0x08098820 | Run the selected script before the next page. |
| ScriptLibrary::Script43 | 0x0805f430 | Request Tutorial through TaskManager::RunSoftware with scale 1.0. Task execution is unavailable here. |
| HUDInterface::CloseGame | 0x0806c7a0 | Sound, disconnect/reset, local page/location, unchecked SaveGame, pause/reset and main menu. Standalone deliberately uses checked save-before-retire. |

Started uses blank default headings, body at (100,210,340,15), and OK at
(300,350,50,20) leading to page 7. Setup uses Gateway/Setup complete, body at
(50,120,400,280), Yes at (300,350,50,20) with Script43 then page 0, and No at
(200,350,50,20) leading to page 0. Login uses Gateway/Logon complete, body at
(170,210,270,15), and OK leading to page 0. Common title/subtitle bounds are
(80,60,350,25) and (80,80,350,20). English button centering retains separate
integer halves. These are layout mechanisms; selected Lua chooses the page.

## Source and standalone decisions

The read-only source remains clean at 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e.
The [seven-path comparison](../source-revisions/2026-11-04-desktop.json) records
Desktop, HUD, MenuController, GameSession and gateway references against the
immutable import inventory. Source kGatewayBooted enters Started, not Links.
Source MenuController preloads login and catches failed logoff saves while retaining
Desktop. Source GameSession saves a disconnected copy before committing it. These
are supported source failure contracts, not evidence of native checked storage.
No source Common, storage backend, tutorial, audio or autosave code is copied.

[Desktop](../../src/app/desktop.h) owns the shared controls/dialog, HUD/map/remote
components and views. Preparation sees a completed candidate and draws its first
frame before active state changes. Registration/drawing order follows the adopted
HUD-before-remote contracts. Textures for a later remote page prepare at that page
request; failure leaves the current page intact. This is not an all-page resource
preload. Services/renderer/stable GameSession outlive the owner. A transient session
revision disables retired views, independently of RNG values and save generations.

SessionCompletion captures a validated completed copy, original encoded state and
revision. Complete rejects changed live state, then publishes through existing
SessionStorage before transferring ownership. Failure retains the original boot,
candidate and fully prepared Desktop for explicit Yes/No retry. There is no rule
replay, reseed or repeated delivery. Scalar-only start binds live components and
rebases UI motion after publication. Return prepares login before discarding
transient state. Source-owned wire formats remain unchanged.

Frontend updates the clock once before UI. Desktop gives children event timestamps
and dispatches its shared manager once. No child event handler redispatches input.
Paused world-dependent work stops while toolbar/notification/overlay animation
finishes. Positive speed keeps the SDL timeout loop awake; a quiescent paused
screen may wait for input. Immediate custom boot completion also wakes handoff.
Rendering restores caller clip/blend and draws overlays last.

Logoff first prepares/draws fresh login, then saves a disconnected state copy with
a home-only active route. Saved route, date, speed and supported world state remain.
Only success retires Desktop/session. Failure keeps live state and reports a modal;
another explicit logoff retries. Clock-provider failure freezes time and queues
one visible error. Neither failure runs a default rule. No quit-time save or
autosave is introduced.

## Pack mapping

Target `org.hackerelite.base:desktop.navigation` uses desktop-navigation-v1 and
transient `start(string)/request(string,string) -> nil`. Scoped show_gateway,
show_links and show_message hosts stage one effect, committing after a valid nil
result. Failed requests discard prepared page/view ownership and cancel navigation;
other providers retain their own scopes. Silence suppresses default transitions.
Custom start must supply a supported page or Links before entry can be saved.
Allocation failure during final control registration is not a tested rollback
contract. See the [authoring contract](../CONTENT_PACKS.md#implemented-m11a3c-desktop-navigation).

`desktop.gateway.*` carries native prompts/tooltips and authored tutorial feedback;
`desktop.unavailable.*` owns default unavailable navigation text. Engine-owned
retry/logoff/clock errors use base IDs. en-xa expands authored and native text.
No route, read flag, task or mission execution is invented. API 1 and wire versions
remain fixed. Base 0.29.0/runtime v29 reject preceding v28 gameplay records unchanged;
catalog-only contributions remain compatible. Required-feature capacity rises
from 32 to 64 for the base's 33 flags, preserving known/duplicate/name checks.

## Checks and limits

The public desktop journey uses authored image/font fixtures and temporary profiles.
It checks native prompt order, component presence, selected custom text/navigation,
shared modal blocking, one input/clock pass, paused scheduling, completion save-before-
entry, retained retry without source images, POSIX partial writes, failed logoff
preservation, stale/canceled completion and disconnected saved state. Custom checks
cover silence, retained locals, alternate start, duplicate effects, staged page/Links
errors, wrong results, text authority, module scope and instruction exhaustion.
Session-startup checks still cover failed destination preparation and Return.

Exact build/install/backend results are recorded in [historical slice log](../STATUS.md#historical-checks).
CI configuration is separate from platform execution. No retail-resource rendering,
native runtime/pixel/timing/audio/gameplay comparison, Linux/Windows execution,
arm64 macOS or minimum-compiler execution was performed in this slice. Tutorial,
full map/navigation/readers, world/task simulation, autosave, audio, native saves and
provider-state transport remain outside this result.
