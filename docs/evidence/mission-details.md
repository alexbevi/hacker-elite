# Mission details

The [mission view](../content/runtime.md#mission-details) connects a captured
assignment to the composer, abandonment and the selected Tutorial rule.

## Native reference

Read-only Ghidra inspection verified project `/Users/alex/Uplink.gpr`,
program `/Linux/uplink.bin.x86`, x86:LE:32:default/gcc and base 0x08048000.
The imported SHA-256 is
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
The program is analyzed. Function reads retain saved revision
`1792877132011:57ded7a6:3`, with no unsaved changes. Manager identifies the
ready Uplink process. Its doctor reports the known basename/path mismatch,
while exact-path MCP reads succeed.

| Native function | Address | Recovered contract |
| --- | --- | --- |
| MissionInterface::Create | 0x0807bbf0 | Employer/payment reveal over 100 ms, description over 200 ms, scrollable details and attached links/codes. At 1024×768 the title is 728,190,289×15 and the detail region is 728,285,289×413. Close, Reply and Abandon are 95×15 at x728, 825 and 922, all at y703. |
| LocalInterfaceScreen::CreateHeight | 0x0807a350 | Scaled local panel background and border. Mission's height ends at y721 at the logical reference size. |
| MissionInterface::SetMission | 0x0807bb60 | Capture the indexed mission pointer. |
| MissionInterface::Update | 0x0807b9e0 | After strictly more than one whole second, close if the indexed mission pointer changed. |
| MissionInterface::TitleClick | 0x0807ba90 | Title and Close select local screen zero. |
| MissionInterface::ReplyClick | 0x0807c5e0 | Check indexed pointer identity, open SendMail and prefill contact, subject and completion-claim text. A stale mission closes. |
| MissionInterface::AbandonClick | 0x0807c890 | First release changes the caption to ! ABANDON !. Second release validates identity, invokes MissionFailed, destroys/removes the mission and closes. |
| Mission::GetFullDetails | 0x08104240 | Return the mission-owned detail string. |

Reply's subject is `Mission completed`. Its body starts with
`I have completed the following mission:\n`, includes the current description,
then requests the remaining payment and additional data. These bytes are in
`desktop.mission.reply.*` catalogs. They describe a draft claim. Reply itself
does not evaluate the mission.

## Footer drawing

`opengl_initialise` (`0x08051970`) installs `button_draw` (`0x08054490`)
as the default ECL renderer. Each footer button retains it because
`EclRegisterButtonCallback` (`0x08179510`) replaces only mouse-up.
`button_draw` sets a clip for that button, fills it with `ButtonNormal`,
`ButtonHighlighted` or `ButtonClicked` theme colors, draws the centered
caption and disables the clip. The passive mission headers use
`textbox_draw` (`0x080551e0`), which also draws its background in its own clip.

The form renderer draws a themed background under each header and footer
caption. The shared text painter restores its caller's clip after each draw.

## Ownership and content mapping

[Lua](../../packs/hacker-elite/src/ui/panes/mission.lua) composes the view,
chooses the refresh interval and handles actions. Desktop prepares the pane
before retiring the preceding local view, selects its notification after
publication and feeds `TutorialPane::Mission` into task dispatch. Close and
the selected notification return to local-none. Replacing the pane retires
its controls, scroll capture, captions and owned feedback.

The indexed mission ID replaces the native borrowed-pointer equality check.
Header/body/host text is captured at view creation. Reply rechecks identity
and resolves the live mission contact/description into a MailReplyRequest.
Desktop checks that request against its still-current pane and preflights
MailComposer before replacement. The existing composer owns draft editing,
attachment retention and field reveal. Opening, closing and replying do not
save by themselves.

The [notification adapter](../../src/app/notification_document.cpp) resolves
employer, description, details and linked host names through their saved
producers. Attached links keep session order. As in the previous standalone
view, details omit [mission-owned codes](../content/sessions.md) even when
present. Display of these codes remains a native parity gap.

The [abandonment controller](ordinary-missions.md#ms6b-abandonment-controller)
connects the second release to selected failure consequences. The first
release changes only the button label. A stale second release closes
without affecting another assignment.

## Mission Close hint

Tutorial::RunTutorial1 at 0x080e14f0 registers
`EclSuperHighlight("mission_close")` at step 27 and clears it at step 28.
The default view supplies that live control and the Lua rule selects the existing
`close-mission` semantic target.

The recovered rendering order also explains its occlusion.
EclSuperHighlight at 0x08179840 sends the halo to the back through
EclButtonSendToBack at 0x08178190. EclDrawAllButtons at 0x08179480 draws that
list in reverse. LocalInterfaceScreen::BackgroundDraw at 0x0807a570 later
paints the panel, using SetColour at 0x0804fe00 and opaque glColor3f colors.
This implies that the mission panel covers the Close halo. Desktop retains
the background hint pass. The replay checks the selected hint, its occlusion
and its release on Close. This is an inference from rendering control flow,
not a captured retail frame.

## Verification

[Lua scenarios](../../tests/lua/scenarios/mission.lua) check geometry, footer
pixels, reveals, confirmation, pane replacement, stale selections, translated
text, claim storage and failed publication. The
[host fixture](../../tests/mission_pane.cpp) reopens saved outcomes in fresh
processes. A [replacement view](../../tests/fixtures/view-packs/alternate-mission/src/ui/panes/mission.lua)
changes the layout, poll behavior and claim framing.

The [tutorial replay](../../tests/tutorial_replay.cpp) exercises the Close
target. The [chapter playthrough](../../tests/tutorial_hack.cpp) uses the
mission reply and attachment path. These synthetic checks leave physical
input and retail audiovisual parity unverified.
