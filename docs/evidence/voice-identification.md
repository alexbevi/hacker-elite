# Voice identification

Read-only recovery uses `/Users/alex/Uplink.gpr`, `/Linux/uplink.bin.x86`,
x86:LE:32:default/gcc, image base 0x08048000 and SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
The responding project/program and revision 1792877132011:770c9b27:4 match the
pinned reference, with 6710 functions and no unsaved changes. No native data or
analysis was changed. These are decompiled control-flow findings, not an observed
native execution or visual/audio comparison.

## Child identity decision

VoiceAnalysisScreenInterface::StartVoicePlayback at 0x080b7df0 sets interface
state 1 and the denied image. FinishVoicePlayback at 0x080b8410 resolves the
current screen's computer, then its owning Company. A missing company asserts.
It compares the supplied name with the raw administrator buffer at Company+0xf8
using strcmp. Equality sets state 3 and accessgranted.tif; inequality sets state
4 and accessdenied.tif. There is no Person lookup, status check, account lookup,
truncation or sanitization in this comparison.

ClickAccess at 0x080b84e0 does nothing unless state is 3. Success supplies
RemoteInterface::SetSecurity("Admin", 1), then runs the child's configured return
page when it is not -1. Comparison success alone does not navigate or complete
the bank's other requirements. The bank's voice child is type 27 and returns to
parent page 6, alongside password and cypher children.
[Bank construction and administrator storage](password-administration.md#bank-administration-is-a-parent-challenge).

## Voice child controller and checked return

The child was re-read on 2026-11-18 in the same pinned program, revision and clean
database. Direct MCP program options confirm Analyzed=true and the full imported
SHA-256 above. The manager doctor reports a name/path mismatch for this already
open program; list_open_programs and get_metadata identify the exact path,
architecture and image base. No instance switch or database mutation was needed.

Create at 0x080b7e20 registers seven controls. The bank constructor at 0x08157500
supplies its captured title, subtitle Voice print analysis required and return 6.

| Control | Native bounds | Behavior |
| --- | --- | --- |
| voicescreen_maintitle | 80,60,350,25 | Configured screen title. |
| voicescreen_subtitle | 80,80,350,20 | Configured subtitle. |
| voicescreen_instructions | 50,130,400,15 | Full instruction, zero-duration caption registration. |
| voicescreen_background | 50,180,380,150 | Green/blue background and border. |
| voicescreen_analysis | 75,225,100,50 | 25 waveform vertices. |
| voicescreen_sentence | 185,225,250,50 | Three-line verification sentence with default caption reveal. |
| voicescreen_access | 300,300,100,20 | Initial accessdenied.tif; Access accepts state 3 only. |

The sentence bytes are `Hello.  I am the system administrator.`, newline,
`My voice is my passport.`, newline, `Verify me.`. EclRegisterCaptionChange at
0x08178780 supplies strlen*50 ms to the explicit-duration overload 0x08178710.
ReturnKeyPressed at 0x080b7ba0 returns false; Enter is not an Access shortcut.
Remove at 0x080b7d80 removes all seven controls. RemoteInterface::RunScreen
0x080ae120 allocates a new VoiceAnalysisScreenInterface for type 27; a newly
entered child therefore starts with constructor state rather than a retained match. DrawBackground at 0x080b81b0
uses the native green/blue corner colors and blue border. DrawAnalysis at
0x080b82c0 uses red=green=0.1, blue=height/40, width/25 spacing and bottom minus
height, followed by a white border. DrawAnalysis was rechecked at revision
`1792877132011:0c9fe5fc:47`.

Both constructor copies 0x080b8640/0x080b86a0 draw RandomNumber(40) for each of
25 heights, then set sample time and state to zero. Update at 0x080b7cb0 uses
density 40 only in playback state 1 and 10 otherwise. One update occurs strictly
after sample time+75 ms; it subtracts density/4, adds RandomNumber(density/2)
and clamps to 0..density. Disassembly at 0x080b7d5b..0x080b7d6e temporarily sets
truncate rounding for the accurate-time integer store. It does not catch up
multiple waveform samples. Start updates the playback state and access bitmap.
The waveform sample time and sentence reveal continue. The constructor and
Update were rechecked at revision `1792877132011:0c9fe5fc:47`. The default
[pack waveform rule](../content/file-tools.md#voice-waveform-rule) shares the
sampling behavior with the Analyser while each owns its presentation RNG.

The [Lua form](../../packs/hacker-elite/src/ui/screens/remote_voice.lua)
places the controls and declares the shared canvas plot's colors and baseline.
[VoiceAnalysisPage](../../src/app/voice_analysis_page.h) retains the checked
playback result, separate presentation RNG and monotonic truncated millisecond
observations. The [pack presentation view](../content/authentication.md#voice-child-and-playback-publication)
selects the waveform profile and indicator from playback events.
The instruction appears in full. Sentence reveal uses complete UTF-8
graphemes for custom text. Bounded SDL geometry adapts the
native GL drawing. These choices do not establish native raster or audible parity.
The remote.voice catalog supplies the sentence, instructions, subtitle,
result captions and fallback title. Banks and mainframes use the company
name. The LAN main server has its own title.

The analyser window's typed callback resolves the current child independently
for Start and Finish. A newly entered child can receive Finish without observing
Start, matching the native current-screen lookup. Finish invokes the selected
world.voice-identification query and retains its owned partial candidate behind
a weak page proof. Starting/replacing a result invalidates its predecessor even
when registrations stay unchanged. Preparation captures complete world, page,
connection epoch and result generation before either analyser or child publication.
Access retains the checked result for retry without another identity query.
GameSession's checked return maps it only to the voice requirement and composes
selected parent Monitor trace requests. It supplies no full remote authority,
Login/Password event, requirement reset or score increment.

The [canonical child contract](../content/authentication.md#voice-child-and-playback-publication)
defines the view API and playback lifetime.
Synthetic checks run the real analyser and child together with default/custom
identity and catalogs, audio/text preflight failures, replacement between Play
and Finish, replay/epoch/world guards, retryable return preparation and partial
authority. Default/custom child captures use synthetic fonts and images. Desktop
bank entry and the three-child journey now use the
[checked bank flow](../content/authentication.md#bank-administration-and-computer-logs);
there is no password-only Administration shortcut.

## Playback and acquisition dependencies

VoiceAnalyser::PlayClick at 0x080e7600 accepts only task state 4. It resolves the
stored sample name to a Person for that person's voice index, plays
`sounds/analyser/verifyme%d.wav`, enters state 5 and sets an accurate-time deadline
8000 ms later. If the current remote page is type 27, it starts that page's
playback state. VoiceAnalyser::Tick at 0x080e62e0 pauses when the interface is
hidden. When state 5's positive deadline is strictly earlier than current
accurate time, it restores state 4, clears the deadline and, if the current page
is type 27, passes the stored name to FinishVoicePlayback. It resolves the current
page at completion, rather than retaining the original page pointer.

The same Tick starts recording when awaiting input on a type-29 voice-phone page
in phone state 3. It captures the phone computer's company field as the person
name and its IP as the phone identity. Phone state 5 advances recording to
analysis state 3 with a 5000 ms accurate-time deadline, after which playback
becomes ready. Phone-screen departure during recording resets to awaiting input;
the native function then continues its remaining observations. The standalone
controller now guards departure with typed current-phone observations.

VoicePhoneScreenInterface::Create at 0x080b8850 resolves the computer's company
field to a Person and reads voice index/status. Status 0 chooses 2+R(3) rings;
other statuses choose 6+R(3) rings and no answer. It separately chooses 3+R(2)
speech iterations and a first deadline 1000 ms later. Update at 0x080b8c80 runs
only while visible and strictly after the deadline. Ringing decrements once per
update and sets the next deadline 2500 ms later, playing ringout.wav. An answered
call then opens the channel and waits 1500 ms; each speech step decrements the
counter, schedules 2500 ms and plays `sounds/analyser/hello%d_%d.wav`. The final
speech step already sets state 5. The following update reports connection lost
or no answer, clears the deadline and plays phonepickup.wav. These presentation
steps map to the [phone view](../content/authentication.md#voice-phone-calls).

VoiceAnalyser::SetTarget at 0x080e6da0 additionally allows version >=2 sample-file
loading and storage through a DataBank. Loading extracts the title's first token,
resolves a VLocation and requires its computer type 32; the sample name comes
from that computer's company field. It sets download work from file size and
gateway bandwidth. Storing constructs a one-unit Data entry titled from phone IP
and sample name. The [analyser evidence](voice-analyser.md) now records download numeric conversions,
stored file details and interface lifetime. Selected download work candidates are
implemented; file targeting and placement publication remain unsupported. Native waveform updates consume RNG;
standalone presentation must use its presentation RNG under the ownership contract.

## Phone routing and presentation

The same pinned program/revision was read again for this implementation.
WorldGenerator::GenerateVoicePhoneSystem at 0x08156190 creates an unlisted type-32
computer, with the person's raw name as company, trace speed 0/action 1 and a
GenericScreen type 29. Screen title is the person name and subtitle is the phone IP.
RemoteInterface::RunScreen at 0x080ae120 dispatches type 29 to the phone interface;
RunNewLocation at 0x080aed20 uses the normal remote location and offline/private
checks. Connection::Connect at 0x08120520 writes ordinary route logs for every
computer with no type-32 exemption. WorldMapInterface::AfterPhoneDialler at
0x08086e80 retains the current route; LinksScreenInterface::AfterPhoneDialler at
0x080a1200 disconnects/resets and adds the quick-link destination before connecting.
Both then call RunNewLocation. The standalone keeps its existing selected connection
and access-log publication rather than adding a phone-specific log rule.

Create at 0x080b8850 registers title `{80,60,350,25}`, subtitle `{80,80,350,20}`
and transcript `{40,140,300,250}`, with no call-specific input or disconnect button.
It resolves World::GetPerson(computer.company), reads voice/status, draws rings
before speech count and schedules the first update 1000 ms later. Its timings are
presentation under the standalone ownership contract, including the ring/speech RNG.
Update at 0x080b8c80 checks a strictly earlier deadline and runs one branch per call.
Ring and speech delays are 2500 ms; connected-to-speech delay is 1500 ms. The final
speech decrement sets state 5 before playing the sound. Four speech iterations
select suffixes 0,2,1,0; three select 2,1,0. State 5's next update appends terminal
text, plays phonepickup.wav and clears the deadline. It does not disconnect the
underlying computer connection. AddToText at 0x080b8b20 appends complete strings.
IsVisible at 0x080b87f0 checks title registration; Remove at 0x080b8810 removes all
three controls. Hidden updates leave the absolute deadline intact. Disassembly
confirms truncation: Create uses FNSTCW at 0x080b8a4f, MOV AH,0x0c at 0x080b8a5e,
FLDCW at 0x080b8a64 and FISTP at 0x080b8a67, then restores the control word.
Update repeats the temporary truncate control word for all three deadline writes
at 0x080b8d63, 0x080b8e15 and 0x080b8eaa.

The standalone maps availability to selected `world.voice-phone` and the layout,
cue order and delays to [remote-phone](../../packs/hacker-elite/src/ui/screens/remote_phone.lua).
The phone snapshot adapter validates captured ordinary-person/status facts, uses a separate
presentation RNG, preflights catalog text and compares exact control identities
plus session/access epochs. Its monotonic millisecond deadline uses
truncated doubles, avoiding the native signed-int clock range. The default ring,
speech, strict-deadline and single-observation order is retained. No call state is
saved, no voice sample is acquired and no child identity is published by this page.
English `remote.phone.*` owns the visible formats/messages. Saved phone links work
through quick connection and map routing; IP Lookup discovery is still missing.

IPLookup::Tick at 0x080c6440 supplies that discovery dependency. Visible state 1
strips carriage returns from the display, resolves World::GetVLocation by exact
address, displays location.name and calls Agent::GiveLink on success. Missing
locations show "IP Not found". It enters state 2 and restores "Enter IP" only when
wall-clock time is strictly more than five seconds later. GoClick at 0x080c6790
sets state 1 only from idle, otherwise resets to idle. This is recovery only;
the tool has not been implemented.

The synthetic phone check covers default statuses including signed extremes,
selected replacements/errors/cancellation, saved read continuation, exact named
person resolution, all six ring/speech combinations for answered and unanswered
calls, fractional/strict deadlines, hidden/resumed observations, no catch-up,
final-speech ordering, terminal silence, global disconnect, native control bounds,
catalog preflight rollback and Desktop phone connection logs. Pixel checks verify
both headings from the same pre-presentation surface used for the saved capture,
including repeated Desktop connections. Synthetic layouts were inspected with
Metal and the software renderer. Commands and synthetic pixels do not prove audible output,
physical-device input or native visual parity. Bank voice and the full tracing
goal remain unfinished.

## Administrator phone discovery

The contact callbacks and text helpers were re-read on 2026-11-18 using the same
pinned program and revision above. No database or executable changes were made.

The same pinned reference establishes a normal acquisition path without IP Lookup.
WorldGenerator::GeneratePublicBankServer at 0x08157500 sends About Us to page 1,
with subtitle Company data, GenericScreen type 28 and return page 0.
RemoteInterface::RunScreen at 0x080ae120 dispatches type 28 to
CompanyInfoScreenInterface. Its Create at 0x0808ed70 reads the company's managing
director name at +0x78 and administrator at +0xf8, resolves both through
World::GetPerson, and presents separate name, email and telephone rows. The
administrator's add control is companyscreen_adminadd at {285,211,13,13}, with
tooltip Add this phone number to your contact list. Creation requires a resolved
administrator Person and a phone string absent from the player's saved links.
It does not reject the single-space phone sentinel until the click handler.

The full Create branch resolves both people before formatting contacts. If either
lookup fails, both email and telephone captions become Unlisted; the raw name
captions remain separate. Each Add button is nevertheless tested independently
against that role's resolved Person and HasLink result. An unavailable director
therefore does not by itself remove a resolved administrator's Add control.
This is relevant to old standalone worlds with an unknown director. When both
resolve, getNameEmail 0x0808ed00 replaces each space, period and apostrophe with
an underscore, preserving case and other bytes. Create formats each role as
sanitized-person@sanitized-company.net and the phone caption as tel. plus the raw
phone. It does not use the company's mailbox identity for those displayed emails.

Agent::GiveLink at 0x08100cf0 prepends only a missing link, bounds the identity to
23 bytes and always reveals the resolved shared location, even for an existing
link. Its Player Links refresh is conditional on being at the gateway on the
Links screen. The contact action itself does not connect.
VLocation::SetDisplayed 0x0816f680 writes the visibility byte at +0x65. Standalone link/reveal publication uses the
existing display representation, retaining special visible markers.

AdminAddClick at 0x0808f910 resolves the current computer's company and its current
administrator Person, then reads the phone string at Person+0xc0. If the person
exists and that string differs from the literal single-space sentinel, it calls
Agent::GiveLink with the phone identity. It then removes the clicked control,
including the no-person/no-link path. It does not connect or run IP Lookup.
The player can subsequently use the saved link through the implemented phone
controller. MdAddClick 0x0808fa90 performs the same action using director +0x78.
BackClick 0x0808f850 follows the GenericScreen next-page field, and
EscapeKeyPressed 0x0808f8f0 invokes BackClick. The bank's captured next page is 0.
Remove 0x0808ec40 retires every named control. textbutton_draw 0x080554b0 invokes
text_draw 0x08054f10, which clips to the control rectangle and draws wrapped
lines at x+10/y+10 with 15-pixel leading.

The standalone now retains the first director identity through selected
administrator initialization without another selection draw or factory call.
[Current storage boundary](../content/records.md#selected-company-administrators)
preserves known raw values and leaves unknown historical directors unknown when
all administrators are known. Director storage is independent of the company
mailbox and administrator replacement. The selected
[contact view](../../packs/hacker-elite/src/ui/screens/company_contacts.lua)
shows unknown names as Unlisted and routes Back/Escape to the bank menu.
Desktop preflights each Add before GameSession checks the captured complete
world, revision and connection epoch. It preserves the unclicked role's Add
availability even when both roles share a phone. Discovery consumes no gameplay RNG.

Standalone differences are explicit: the current actor model has phone facts only
for ordinary population owners, so Player/mailbox phones remain unavailable.
Unknown historical directors use the same coupled contact fallback as an
unresolved native director. Captions use owned UTF-8 storage and clip to native
rows instead of copying through native temporary buffers. Changed captured role/phone facts reject
a pending Add instead of using a newly selected owner behind stale text. Failed
preflight retains the old source; committed changes retain the other button's
visibility, while old C++ callback owners retire.
[The contact contract](../content/authentication.md#company-contact-discovery) owns
the API and scope. Synthetic macOS checks cover formatting/bounds, independent
buttons, unknown directors, link/reveal/RNG publication, failure rollback, stale
worlds and connection epochs, fresh-process storage and saved-link calling.
Native visual/audio or physical-input parity is not established. The analyser,
voice child and Desktop bank entry use the checked three-child flow. IP Lookup
independently discovers saved Links; it is not a prerequisite for this contact path.

### Ordinary-company public entry

Read-only recovery on 2026-11-20 retained the exact binary and clean revision
above. WorldGenerator::GeneratePublicAccessServer at 0x08159e60 creates TYPE 1.
Page 0 is a MessageScreen titled with the raw company name, subtitle Public
Access Server, body equal to the generated computer name, and OK leading to
page 1. Page 1 is a GenericScreen titled with the same company, subtitle Company
data and screen type 28. It receives no SetNextPage call.
GenericScreen::GenericScreen at 0x0810ea70 initializes that field to -1.
CompanyInfoScreenInterface::Create at 0x0808ed70 therefore omits Back for this
page. BackClick 0x0808f850 only navigates when that field differs from -1;
EscapeKeyPressed 0x0808f8f0 delegates to it, leaving ordinary contacts open.
This differs from the bank's explicit return to page 0.

MessageScreenInterface::Create 0x080a5400 uses the shared title/body rectangles,
reveals the body over 2,000 ms, and makes OK 40 by 20 at 300,370. Click
0x080a59e0 dispatches the configured page and computer; ReturnKeyPressed
0x080a5890 dispatches the same next page without waiting for reveal completion.
No permission or account screen appears between the welcome and contacts.

The [public welcome view](../../packs/hacker-elite/src/ui/screens/public_welcome.lua)
formats the canonical company and computer names through `public-service.company.*`
and requests contacts on OK or Return. Desktop retains financial and initialized
service routing precedence, applies
selected connection admission, and preflights the welcome before committing the
connection. It preflights contacts before retiring the welcome. The contact
view omits Back on this family and uses the same checked Add mechanism as
bank About Us.

The synthetic company-contact check exercises ordinary and bank routes,
default/replaced catalogs, early Return/keypad Return, native no-return behavior,
rendered contact text, failed welcome/contact publication, phone discovery,
saved restart and subsequent administrator phone calling. The shared public
service entry check protects bank/InterNIC routing and presentation. These
checks do not prove native pixels, audible calls, physical input or a complete
paid remove-computer journey.

## Standalone mapping

The [voice candidate contract](../content/authentication.md#voice-identification-candidates)
maps the child identity decision to world.voice-identification and
src/game/security/voice_identification.lua. C++ identifyVoice lives beside WorldAuthentication,
validates the canonical session and captures the company's optional administrator.
Lua owns equality and the resulting identity/denial. Each query uses the selected
ContentSet activation; custom account/password providers retain their six-entry API.

Missing historical administrator metadata rejects in the default provider rather
than inventing a native name. Known-empty and unresolved names remain literal.
UTF-8/NUL/bounds checks and missing-canonical-owner rejection are deliberate
standalone validation differences from native fixed buffers/assertions.

The query publishes nothing. C++ owns task/page lifetime, accurate-time
presentation, audio, controls and the checked child/parent mechanism above. New gameplay
availability or file-transfer policy must use selected rules; this query does
not authorize those operations or introduce a Lua UI behavior.

The focused synthetic check covers exact/case/whitespace/semicolon/UTF-8/bounded
names, known-empty/unresolved metadata, sibling ownership, saved continuation,
changed metadata, fresh custom selection, cancellation, malformed/duplicate/
errored outcomes and unchanged complete session bytes. It does not prove live
playback, physical input, audible output, parent authorization or native full-world
parity. The separate bank journey covers live entry; the tracing goal remains unfinished.
