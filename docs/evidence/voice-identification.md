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
the native function then continues its remaining observations. A safe standalone
controller still needs an explicit lifetime/cancellation design for that path.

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
steps have not been implemented by the identity query.

VoiceAnalyser::SetTarget at 0x080e6da0 additionally allows version >=2 sample-file
loading and storage through a DataBank. Loading extracts the title's first token,
resolves a VLocation and requires its computer type 32; the sample name comes
from that computer's company field. It sets download work from file size and
gateway bandwidth. Storing constructs a one-unit Data entry titled from phone IP
and sample name. File targeting, download numeric conversions and placement
publication remain outside this slice. Native waveform updates consume RNG;
standalone presentation must use its presentation RNG under the ownership contract.

## Standalone mapping

The [voice candidate contract](../content/authentication.md#voice-identification-candidates)
maps the child identity decision to world.voice-identification and
scripts/voice_identification.lua. C++ identifyVoice lives beside WorldAuthentication,
validates the canonical session and captures the company's optional administrator.
Lua owns equality and the resulting identity/denial. Each query uses the selected
ContentSet activation; custom account/password providers retain their six-entry API.

Missing historical administrator metadata rejects in the default provider rather
than inventing a native name. Known-empty and unresolved names remain literal.
UTF-8/NUL/bounds checks and missing-canonical-owner rejection are deliberate
standalone validation differences from native fixed buffers/assertions.

The query publishes nothing. C++ will own task/page lifetime, accurate-time
presentation, audio, controls and checked child/parent navigation. New gameplay
availability or file-transfer policy must use selected rules; this query does
not authorize those operations or introduce a Lua UI behavior.

The focused synthetic check covers exact/case/whitespace/semicolon/UTF-8/bounded
names, known-empty/unresolved metadata, sibling ownership, saved continuation,
changed metadata, fresh custom selection, cancellation, malformed/duplicate/
errored outcomes and unchanged complete session bytes. It does not prove live
playback, physical input, audible output, parent authorization or native full-world
parity. Bank entry and the tracing goal remain unfinished.
