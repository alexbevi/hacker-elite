# Obituary and Disavowed presentation

## Native identity and routes

Read-only recovery uses `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base `0x08048000`, imported SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
The responding revision is `1792877132011:770c9b27:4`, unsaved false. No native
execution or database changes were performed.

| Qualified function | Address | Observed contract |
| --- | --- | --- |
| App::LoadGame | `0x0804de90` | A successfully loaded game with speed -1 becomes speed 0 and opens main-menu screen 5 before dynamics loading, disconnect/reset and live world entry. |
| MainMenu::RunScreen | `0x080ec430` | Removes the old screen and closes the game before constructing the requested menu. Screen 1 is Login, 5 Obituary, 7 Disavowed and 8 TheTeam. |
| Game::Load / Save | `0x0805af20`, `0x0805acd0` | The -1 branch loads/saves the obituary instead of world/interface/view data. Speed 0 does not save. |
| Game::Update | `0x0805ab80` | World/view/interface updates require positive speed. |
| App::Update | `0x0804dad0` | Live game-over saves the current handle, stops the game and selects the interstitial from nuke/demo/warez/plot flags. The ordinary route is Disavowed, screen 7. |
| DisavowedInterface::Create / Update | `0x080e8e90`, `0x080e8d00` | Starts with a blank caption; strictly more than four wall-clock seconds reveal the narrative and another four reveal Return. |
| DisavowedInterface::ReturnToMainMenuClick | `0x080e8f30` | Opens Login directly. It does not automatically open the obituary. |
| ObituaryInterface::Create | `0x080f00a0` | Displays captured statistics/reason, award bits 0..15 and the return/makers controls. Requests main-menu music when enabled. |
| ObituaryInterface::ReturnToMainMenuClick | `0x080f0e60` | Opens Login. |
| ObituaryInterface::PiClick | `0x080f0e30` | Opens main-menu screen 8, TheTeam. |
| MainMenuScreen::Create | `0x080ecae0` | Draws the centered 425x60 logo at y=75. At the standalone 1024-wide canvas, x=342. |
| ObituaryInterface::LargeTextDraw / MediumTextDraw | `0x080f0e90`, `0x080f0fd0` | Clip to the control, clear, draw white at alpha .85 using x+10 and baseline y+3+h/2 with fonts 7/6. Hover/press draws a border in that color. |
| textbutton_draw / text_draw | `0x080554b0`, `0x08054f10` | Clip/clear, wrap small text at the full control width with x+10, initial baseline y+10 and 15-pixel line spacing. Hover/press adds TextBorder. |
| SetColour / border_draw | `0x0804fe00`, `0x080529a0` | Theme colors use glColor3f, hence opaque text/borders. Border vertices span x..x+w-1 and y..y+h-1. |
| PlotGenerator::SpecialMissionTitle | `0x08144070` | Asserts an index in 0..15 and reads the title pointer table at `0x08205d40`. |
| Uplink/Neuromancer rating labels | `0x08166800`, `0x08166790` | Require indices 0..16 and 0..10, respectively. |

The saved-report route and live interstitial are separate native contracts.
Supported saved fatal seizure events now use the ordinary Disavowed route after
checked save and canonical capture. Admission of new caught events and the escape,
demo/warez and plot branches remain separate work. The live gateway-loss route
is described below.

## Gateway connection loss

Read-only Ghidra inspection of the same Linux binary at revision
`1792877132011:0c9fe5fc:47` confirms these branches:

| Qualified function | Address | Observed contract |
| --- | --- | --- |
| `GatewayNuke::NukeGateway` and `Revelation::Tick` | `0x080c5910`, `0x080d8ab0` | Both call `Gateway::Nuke` (`0x081152c0`) on the Player gateway and reset the current connection. The reset sets `Gateway+0x3c`, which is `Player+0x2ec`. Revelation reaches this reset after its deadline when the plot release flag is clear. |
| `App::Update` and `MainMenu::RunScreen` | `0x0804dad0`, `0x080ec430` | A set gateway flag takes the save-and-close branch even during live play. Save the still-playable profile before stopping it. The gateway flag selects main-menu screen 6, Connection Lost, before the obituary and campaign interstitial branches. |
| `ConnectionLostInterface::Create` and `Update` | `0x080e8710`, `0x080e8580` | Register a blank caption at `(220,230,450,200)`. On the first visible update strictly more than four whole wall seconds later, begin revealing the gateway-loss message and resample time. Strictly more than four seconds after that, register Return at `(width-40,height-40,32,32)` with the exit-game bitmaps. |
| `ConnectionLostInterface::ReturnToMainMenuClick` | `0x080e87b0` | Open Login directly. |
| `Gateway::Save`, `Gateway::Load` and `App::LoadGame` | `0x08113810`, `0x081143b0`, `0x0804de90` | Persist the gateway flag. On playable restore, an installed-ready exchange takes precedence. Otherwise clear the flag, connect to the Uplink Public Access Server, and open the local Upgrade complete page (10). Ordinary playable opens use page 3. |

## Captions and geometry

Coordinates use the native fixed control geometry on the 1024x768 logical canvas.

| Caption/control | Bounds x,y,w,h | Drawing |
| --- | --- | --- |
| Agent | 20,200,200,40 | Large, `Agent %s` |
| Reason | 20,240,400,50 | Wrapped small text |
| Finances / Uplink / Neuromancer labels | 20,300/320/340,140,15 | Medium |
| Credits / ratings | 190,300/320/340,100,15 | Small; `%d credits` and native rating names |
| Special Awards | 20,400,120,15 | Medium |
| Award count | 190,400,120,15 | Small, `(%d out of %d)` |
| Awards | 30+18*visible-index,420,16,16 | Bit order 0..15, `awards/award%d.tif` |
| High-security / systems / lives | 350,300/320/340,300,15 | Small |
| Score | 360,410,200,25 | Large; four spaces before the signed value |
| Return | width-40,height-40,32,32 | exitgame up/hover/pressed images |
| Makers | 5,5,16,16 | pi up/hover/pressed images |

The denominator is the literal 12 even though 16 mask bits can be displayed.
The awards use one image in all interaction states. Tooltips use
`Completed Special Mission '%s'`. The makers tooltip starts with eleven question
marks. The complete strings, addresses, instruction references and independent
format cases are in [the catalog evidence inventory](../../tests/fixtures/login-strings.json), under
`obituary.*`. The title table includes the placeholder names `Mole????`,
`Wargames????` and `12` through `15`; these are retained without invented names.

## Standalone ownership and limits

[TerminalSessionOpening](../../src/game/terminal_session.h) owns the frozen report,
original selected bytes, checkpoint/storage context and current gameplay fingerprint.
It loads through the checked two-slot owner without activating rules or a live
GameSession. An absent/nonterminal record yields no terminal opening. After the
view has prepared resources, text and a private frame, `verifyCurrent` re-reads the
checkpoint/slots and requires the same bytes and preparation fingerprint before
Frontend replaces Login. Failed preparation retains Login and saved files.

[ObituaryScreen](../../src/app/obituary_screen.h) owns presentation, pointer controls,
tooltips, dialogs and weak callbacks. It copies the captured report and resolves
its reason through the existing SessionText authority. It never calls
prepareObituary, copies current world statistics, starts tasks/clocks or autosaves.
Return prepares Login through the existing Frontend owner. Closing the application
has no live session to save. Unsupported rating indices reject presentation while
remaining valid raw stored statistics. Both rating consumers share the existing
catalog key tables in rating_labels.h.

All added text is in the English `obituary.*` catalog namespace. Numeric MF1
patterns use ungrouped decimal formatting to retain native signed `%d` output.
Selected catalogs and complete UTF-8 handles use the existing shaping path; no
partial-byte caption reveal is introduced. No Lua UI behavior, host or schema is
added. The current runtime inventory owns content/version counts; the stored
result remains body 39.

The makers action opens a separate credits screen. In Linux x86 revision
`1792877132011:0c9fe5fc:47`, `TheTeamInterface::Create` at `0x080f3500`
registers four hover targets. `TeamMemberHighlight` at `0x080f3860` changes
the selection only when a different target is entered and starts a caption
reveal. `Update` at `0x080f3420` advances the selected name in 100 ms steps.
`ExitClick` at `0x080f3830` opens Login directly. This path has no profile
or world writes.

[MakersScreen](../../src/app/makers_screen.cpp) uses a text list and authored
contributor summaries under `makers.*`. Details appear on hover and the name
reveals in complete graphemes. Demo/warez/plot-specific live interstitials
are also unsupported.
The standalone record retains other saved world data alongside the obituary;
this UI route does not rewrite it into the native terminal-only format.

## Live ordinary handoff

Read-only follow-up at the same binary/revision verifies Disavowed's body control
at 120,130,450,200, initial single-space caption and delayed 32x32 Return at the
usual bottom-right position. Update uses time() and a strict greater-than-four
comparison for both stages. EclRegisterCaptionChange (`0x08178780`) supplies the
shared target-byte-length times 50 ms caption duration. Return can therefore
appear while the narrative is still typing. It uses the exitgame up/hover/pressed
bitmaps and the existing Return to Main Menu tooltip. The literal narrative,
including the native spelling siezed, lives in English disavowed.body.

[DisavowedScreen](../../src/app/disavowed_screen.h) preflights full text, logo,
Return images/tooltip and detached control before publication. Its C++ owner
preserves whole-second thresholds with a monotonic display clock and uses
CaptionReveal for complete-grapheme updates. Cancelling retires callbacks and work.

Desktop retains the world candidate and delegates terminal publication to Frontend.
The prepared first frame precedes completeTerminal's full-world/rule checks and
checked slot save. Nonthrowing publication then swaps the accepted state and
retires its revision. Desktop destruction precedes GameSession reset, so borrowed
world values stay alive through view teardown. Frontend installs Disavowed with a
fresh post-save presentation origin and stops old effects. No live model remains.
A failure before storage publication retains the old screen, state and due work.

Game::Update (`0x0805ab80`) checks positive speed once, then invokes World,
View and Interface in order. View::Update (`0x080ff490`) is empty;
Interface::Update (`0x08062ef0`) calls local, remote and task owners.
TaskManager::Update (`0x080dbbf0`) can enter SvbCycle after its 100 ms admission
check. Native App notices game-over on its next update and saves the terminal-only
record. The standalone handoff instead saves immediately after the complete world
candidate and retires Desktop before its remaining UI/task pass. It retains the
full world alongside the frozen result, as documented for standalone saves.
This is a deliberate frame-boundary adaptation, not proof of final native task or
pixel parity. World-scheduler continuation and repeated explicit fatal capture
remain preserved independently of that UI teardown.

[The execution contract](../content/security.md#pending-seizure-execution-and-ordinary-endings)
records supported warnings, named-person resolution, repeated fatal calls and
continued same-pass work. This does not add caught-event admission or escape
rating/mail consequences.

## Verification

[The focused controller check](../../tests/obituary_screen.py) exercises the saved
report with every selected gameplay module set to fail on activation, absent world
mask resources, differing live/frozen values, UTF-8 identity, all award bits and
exact native labels. It checks return hover/press, close/reopen without writes,
selected catalog lookup, failed image/text/rating preparation retaining Login,
owned capture, same-generation byte changes, recognized older-slot recovery and
stale publication, plus cancellation. Catalog vectors cover
signed extrema, literal argument content and the unusual award denominator.
Existing Login restore and Status checks cover affected consumers.

Software-rendered captures are inspected for layout. These checks do not establish
physical input, audible music or full native pixel/gameplay parity.
[The ending check](../../tests/seizure_ending.py) separately covers the live
ordinary handoff, failed view/save preservation, strict timing, return without
rewriting and changed-provider frozen reload.
