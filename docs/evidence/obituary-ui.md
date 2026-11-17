# Saved obituary presentation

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

The saved-report route and live interstitial are separate native contracts. This
slice implements the saved-report route. Live seizure dispatch, terminal fact
assembly/publication and the timed Disavowed route remain unfinished.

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
format cases are in [the catalog evidence inventory](login-strings.json), under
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
partial-byte caption reveal is introduced. No Lua behavior, host, schema or VM
contract changes. Base version 0.206.0 retains runtime v199 and record body 38.

The native makers action opens TheTeam, which is outside this slice. The icon and
native tooltip are present, but activation explicitly reports that credits are
unavailable. Demo/warez/plot-specific live interstitials are also unsupported.
The standalone record retains other saved world data alongside the obituary;
this UI route does not rewrite it into the native terminal-only format.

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
physical input, audible music or full native pixel/gameplay parity. Live terminal
publication and the timed interstitial require their own acceptance checks.
