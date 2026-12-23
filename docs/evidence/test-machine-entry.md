# Test-machine entry

This record covers entry to the test machine’s welcome, UserID and main menu. See
[chapter-two evidence](tutorial-chapter-two.md) for the complete supported tutorial
route.

## Native reference

Read-only inspection identifies `/Users/alex/Uplink.gpr`, program
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base `0x08048000`, 6,710 functions
and analyzed true. Imported SHA-256 is
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Reads retain saved revision `1792877132011:770c9b27:3`, unsaved false. Manager
doctor reports the known basename/exact-path mismatch; exact-path MCP calls
succeed. No Ghidra mutation or native runtime execution was performed.

| Native function | Address | Recovered contract |
| --- | --- | --- |
| WorldGenerator::GenerateUplinkTestMachine | 0x0815efb0 | Create Uplink Test Machine at 128.185.0.4. Add the admin/rosebud account with security 1. Page 0 is the welcome message, page 1 UserID, page 2 the menu. |
| MessageScreenInterface::Create | 0x080a5400 | Titles at 80,60 and 80,80; 400×245 body at 50,120 revealed over 2000 ms. Start the test is 160×20 at 240,370, with the same tooltip. No mail-to-self control is requested for this page. |
| MessageScreenInterface::Click / ReturnKeyPressed | 0x080a59e0 / 0x080a5890 | Run next page 1 on the same computer; Return is consumed. There is no wait for caption completion or authentication on the welcome page. |
| UserIDScreenInterface::Create / ProceedClick | 0x080b69b0 / 0x080b75b0 | Shared empty fields, saved-code shortcuts and bounded credential query. Failure reveals Invalid Name or Code. Success publishes record security, plays login.wav, writes a login log, begins a trace for admin and runs next page 2. |
| MenuScreenInterface::Create | 0x080a4830 | Three choices: Access fileserver → 4, View Logs → 3, Console → 5. All require security ≤10; their tooltips are empty. Integer 1000/3 gives arrivals at 333, 666 and 999 ms. |
| RemoteInterface::RunScreen | 0x080ae120 | Reject an explicitly supplied computer different from the connected host. Replace the remote screen and collapse an expanded map; show task interfaces afterward. |

The other three users of the [welcome view](../content/authentication.md#remote-welcome-screens)
also set Log in on page 0 to advance to page 1. In the same binary,
`GenerateInternationalAcademicDatabase` at `0x0815cf60` and
`GenerateInternationalSocialSecurityDatabase` at `0x0815dbe0` install UserID
there. `GenerateGlobalCriminalDatabase` at `0x0815e470` installs the
[high-security parent](criminal-authentication.md) there.

The Test Machine generator sets UserID subtitle Test machine and menu subtitle Test machine
Main Menu. The welcome subtitle is Welcome to the Uplink Test Machine. Its full
native message and button caption map to `remote.test.welcome.*`. The common
UserID form still uses the existing `remote.internal.userid.*` catalog IDs;
host-specific subtitles, menu labels and feedback use `remote.test.*`.
The English welcome body matches the freshly decompiled literal byte-for-byte:
790 bytes, SHA-256 `63b5fa7363ce417dafbac0b56fcf85eabed341a14d6b357ad81a325043d3b5a2`.

The same generator also sets difficulty 30, trace speed 30, trace action 1,
non-targetable status, a type-4/version-1 security system and a 20-unit DataBank.
It inserts Uplink test data, Random file and Sample program with distinct native
metadata. These are evidence for later file/tool/trace recovery. This slice does
not substitute a tutorial timer or manufacture those mechanisms from the prose.
In particular, native admin login's log write and BeginTrace call remain T8b/
the access-log model; showing the menu does not claim those effects exist.

## Standalone ownership

The pack composes the [welcome](../content/authentication.md#remote-welcome-screens)
and [menu](../content/authentication.md#remote-computer-menus).
RemoteComputerPage owns editable fields and saved-code prefill. Desktop
stages a complete page before replacing the old one. A failed welcome
preserves the previous connection and page, a failed form preserves the
connected welcome, and a failed menu publishes no grant or cue.
Saved-link and expanded-map connections use the same session publication API;
chosen bounce routes survive map collapse. Existing grant revocation applies to
disconnect, reconnect and session replacement.

The selected `world.authentication` provider owns the fixed test account and
its three permission thresholds. This is an immutable initialized-record subset,
alongside the profile-backed Internal Services subset. C++ does not compare
credentials or treat saved-code text as a record bank. Later mutable accounts
need a real world record model and must replace this adapter, not run alongside
another active authority. The custom authentication example uses tester/practice,
grants security 7 and disables logs through the same API.

Base 0.101.0/runtime v101 add canonical permission operations `files.list`,
`logs.read` and `console.open` to the existing primitive interface. No export,
host, state schema or saved field is added. The gameplay selection changes;
existing saves reopen under current selected rules with unchanged world data.
Twelve new plain catalog IDs carry the recovered text and explicit standalone
unavailable/denied feedback. Accent-only pseudo text preserves the full welcome
message rather than replacing it with a shorter summary.

Disassembly at 0x080a49d1..0x080a49fe confirms x87 division followed by a
temporary 0x0c00 rounding-control setting and FISTP. The interval truncates
toward zero; it is not rounded to 334 ms.

## Checks and limits

`test-machine-contract` reuses the real Desktop/SDL driver with `--test-machine`.
It exercises saved-link and bounced-map entry, welcome reveal and Return/Start,
the actual selected default/custom authentication rules, empty initial known-code
state, native prefill, wrong credentials, permission dimming, page/provider
failures, retry and disconnect teardown. Temporary profiles and authored art
are independent of retail assets; retail layouts can be supplied separately.
The existing Internal Services driver remains a regression check on the shared
controller. Progress records executed checks and platforms.

Password_Breaker, Trace_Tracker, trace progression/penalties, log writes, mutable
record banks, remote file/console/log operations and chapters 2/3 remain pending.
These checks do not prove physical input, audible playback or native raster
parity. Neither this stateless provider extension nor the transient UI closes
the recurring-gameplay/save/restart acceptance gate.

## Welcome button clipping, 2026-11-13

A fresh read of the same verified Linux program confirms that
MessageScreenInterface::Create at 0x080a5400 registers Start the test at
240,370,160,20 and replaces only its release callback. EclRegisterButton at
0x08179710 retains the defaults installed by opengl_initialise at 0x08051970.
button_draw at 0x08054490 sets the button scissor before its gradient and centred
DefaultText caption. Its palettes are ButtonNormalA/B, ButtonHighlightedA/B and
ButtonClickedA/B. The local macOS retail theme supplies blue normal endpoints
0,0,0.7 and 0,0,0.4, with white DefaultText. This is an ordinary coloured button,
not a bare text link. Ghidra's saved revision remains unchanged and unsaved false;
the manager doctor still has the known basename/exact-path reporting mismatch.

RemoteComputerPage drew the background while the preceding message-body clip,
50,120,400,245, was active. That region ends above the button. The caption painter
then changed the clip, leaving visible text without its background. The shared
[canvas](../../src/app/view_canvas.cpp) clears the previous clip before
drawing the state palette and restores the outer clip afterward.

The existing test-machine driver now checks rendered background pixels outside
the caption for default, custom-account and localized paths. The focused default
case fails before the fix and passes afterward. The same check can use optional
retail resources; no proprietary images or profiles are added to public fixtures.
