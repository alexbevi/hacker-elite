# Voice Analyser

Read-only recovery uses `/Users/alex/Uplink.gpr`, `/Linux/uplink.bin.x86`,
x86:LE:32:default/gcc, image base 0x08048000, SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
The verified connection has 6710 functions, revision
1792877132011:770c9b27:4 and no unsaved changes. The functions and disassembly
below were read on 2026-11-18 without database mutations. This establishes
control flow and numeric conversions, not observed native execution or parity.

## Interface and observation

The window migration rechecked `CreateInterface`, `MoveTo` and `TitleClick`
at revision `1792877132011:0c9fe5fc:47`.
VoiceAnalyser::CreateInterface at 0x080e5a90 creates five PID-qualified controls:

| Control prefix | Bounds | Caption or purpose |
| --- | --- | --- |
| analyser_title | 200,400,275,13 | Voice Analyser; selects the task for targeting. |
| analyser_close | 475,400,13,13 | Close; removes the task. |
| analyser_text | 200,413,188,50 | Awaiting voice input, or voice or data input for version >=2. |
| analyser_analyser | 388,413,100,50 | Waveform. |
| analyser_play | 370,445,15,15 | Plays the analysed recording when ready. |

Creation returns if already visible; otherwise it sets phase 1 even when the
task previously held a recording. It does not clear sample name/phone, waveform
or deadlines. RemoveInterface 0x080e57e0 removes the controls without changing
task state. IsInterfaceVisible 0x080e54a0 tests title registration. ShowInterface
0x080e5530 raises all controls; it does not recreate them. CloseClick 0x080e6d30
calls SvbRemoveTask. TitleClick 0x080e7970 enables follow-mouse and selects the
task. UplinkTask constructor 0x080e53e0 initializes that flag false, and
TaskManager::RunSoftware 0x080dbd50 does not enable it for Voice_Analyser.
TaskManager::Update 0x080dbbf0 moves a selected following task to mouse X+3/Y;
MoveTo adds its control offsets. A new analyser therefore stays at its initial
position until title selection. MoveTo 0x080e5f40
registers movement for all controls and raises them; file loading requests 1000 ms.
SvbCycle(int) 0x0817b060 calls task Tick only when allocated accumulated work
is strictly greater than one; the shared task registry supplies that dispatch.
EclRegisterCaptionChange 0x08178780 delegates to 0x08178710 with strlen times
50 ms. Caption changes replace pending animation, including repeated download
percentages; creation captions are immediate.

Tick 0x080e62e0 returns before observation when hidden. Awaiting phase 1 observes
the current remote page, starts recording only for type 29 in phone state 3,
and captures its computer's raw company/name and IP. Recording phase 2 moves
to analysis when current phone state is 5, including before the last speech
sample's terminal hangup update. Departure changes the caption to Awaiting voice
input and phase to 1, including version 2. Native code then still reads offset
0x20 of the current interface without checking its type. A standalone controller
now guards that unsafe cross-type read: a departed/retired phone returns to
awaiting voice input without reading another page's layout.

Analysis phase 3 records a truncated accurate-time deadline 5000 ms later.
A positive deadline strictly earlier than accurate time changes to ready phase 4
and clears it. PlayClick 0x080e7600 accepts only phase 4, resolves the sample's
raw name to Person, reads voice index, plays sounds/analyser/verifyme%d.wav,
enters playback phase 5 and sets an 8000 ms accurate-time deadline. It starts
the current type-27 voice child when present. At the strictly overdue playback
deadline Tick returns to ready and finishes the current type-27 child with the
stored raw name. It does not retain the starting page. Child identity and
acceptance remain in [the voice evidence](voice-identification.md#child-identity-decision).

MainTextDraw 0x080e7240 draws the native green/blue background, border and wrapped
text. DrawAnalysis 0x080e7370 draws 25 waveform vertices four pixels apart, with
height-dependent red/blue color and a white border. PlayDraw 0x080e78c0 draws
the play icon only when ready; the mouse callbacks share that gate. Tick samples
the waveform once only when accurate time is strictly later than last sample
time plus 75 ms. Awaiting/analysis/ready use density 10; recording/playback use
40, including their transition ticks. File phases use zero. Each of 25 heights
subtracts density>>2, adds RandomNumber(density>>1), then clamps to 0..density.
NumberGenerator::RandomNumber 0x08143e80 still calls rand for bound zero and
returns -1 after its upper clamp. Thus even an all-zero waveform consumes native
RNG. The [pack rule](../content/file-tools.md#voice-waveform-rule) retains that
draw count through the isolated presentation RNG. Tick and RandomNumber were
rechecked at revision `1792877132011:0c9fe5fc:47`.

## Version-2 file loading and storage

SetTarget 0x080e6da0 ignores targets below version 2. Awaiting phase 1 accepts
a DataBank target (object ID 22) with a file at the selected slot. It extracts
the title's first whitespace-delimited token, resolves that exact VLocation and
requires a computer of type 32. It does not check Data type or the rest of the
title. The resolved phone computer supplies the sample name and phone identity;
the title suffix does not supply identity. Native code assigns its source pointer
and slot before validating the token. Standalone checked binding must avoid
retaining invalid or stale pointers. The standalone binds canonical bank/slot
facts only after validating the token and guards deferred publication against
complete-world changes. It identifies remote banks semantically rather than
parsing UI control names.

Successful loading enters phase 6, captures required work, clears completed work,
marks remote sources by the fileserverscreen control-name substring, and moves
the interface to the clicked row. Phase 6's next visible Tick enters phase 7 and
shows Downloading 0%; it spends no work. In phase 7 a remote disconnected source
or a missing source-slot file removes the task before checking units. Each positive
unit increments completed work, registers its percentage caption, then tests
completed >= required. Completion enters phase 4, clears the deadline and shows
Downloading complete / Playback ready. No source check occurs in ready phase 4.
Source transitions, work arithmetic and caption selection have separate pack
contracts. The host checks visibility and source identity, then applies the
selected phase transition or retirement.

The required-work instruction sequence is:

- 0x080e7034 FILD file size, 0x080e7037 FSTP binary32 numerator.
- Gateway::GetBandwidth 0x08113700 returns min(installed modem, gateway limit).
- 0x080e705b FILD that integer; 0x080e7061 FDIVR the stored numerator.
- 0x080e707d FST binary32 quotient without popping or reloading it.
- 0x080e7083 FMUL 45 using the live extended quotient.
- 0x080e7074 sets truncate rounding; 0x080e708f FISTP signed work count.

The non-popping store does not round the live quotient. For size 7 and bandwidth
3 the result is 105; reloading the stored binary32 quotient would produce 104.
Tick's percentage path at 0x080e6914..0x080e6949 uses integer FILD operands,
extended division/multiplication by 100 and truncation; it has no binary32 quotient
reload. A zero required count still consumes its first positive unit and then
completes. Its intermediate division-by-zero percentage conversion remains a
presentation question; the final complete caption immediately replaces it.
Do not add a minimum work count to avoid that display case.

Ready phase 4 can target any DataBank for storage. It constructs a fresh Data
entry, formats phone IP plus space plus sample name, then explicitly truncates
the title to 63 bytes before Data::SetTitle 0x08111ec0. Disassembly stores NUL
at frame offset -0xa8, 63 bytes after the buffer at -0xe7. Data::SetDetails
0x08111960 writes type=1, size=1, encryption=0, compression=0, version=1.0,
remaining field=0. It does not create a type-5 file or clone a source file.
Slot -1 requests FindValidPlacement; IsValidPlacement returning zero permits
PutData and phase 8. Failed placement stays ready. Phase 8's next visible Tick
returns to ready, retaining the sample and work counts. Destination permissions,
checked live placement and UTF-8 title handling belong to the C++ mechanism.
Standalone publication now stores this file with a complete UTF-8 boundary
at or below 63 bytes, preserving native ASCII titles and avoiding partial new text.

## Standalone mapping and checks

[VoiceTransferRule](../../src/game/voice_transfer.h) activates selected
org.hackerelite.base:tasks.voice-transfer through ContentSet::activate.
[The canonical API](../content/file-tools.md#voice-analyser-download-work)
defines required and advance scalar queries. The default preserves the live
binary80 quotient, zero-work behavior and increment-then-test completion.
The rule API contains no native phase numbers, view visibility, control names,
pointer, title, identity, clock or RNG. VoiceAnalyserTask now owns transient
sample/work/source facts and validated binding/storage. The
[pack view](../content/file-tools.md#voice-analyser-view) declares the controls,
waveform style, caption recipes, movement timing, and button actions. The
pack selects a caption recipe from observed phases and work. The shared
canvas renders the samples and labels. The native adapter supplies the sampled
clock, grapheme reveal, movement interpolation, and checked audio publication.
Desktop
supplies a typed current-phone observation; retired pages and connection epochs
cannot keep an old call live. Playback emits start/finish presentation actions. Desktop now resolves the current
bank child and preflights its status; Access and the completed parent separately
publish partial identity and bank-administration scope.

Accurate-time deadlines use truncated monotonic millisecond doubles, avoiding
the native signed-int clock range. Regressing/nonfinite clocks reject. Waveform
RNG is separate per-task presentation state; it never consumes saved game RNG.
SDL geometry uses bounded colors and line segments; synthetic captures are not
proof of the native GL raster or audible output.

The synthetic macOS check uses 264 independently rounded rational required-work
vectors, direct per-unit completion comparisons, zero and signed-boundary batches,
custom work/completion replacements, invalid caller extents, cancellation,
restricted-host/math lifetimes and failed-provider retirement. It exercises both
exports through normal selection and has no retail fixture. The live synthetic
check additionally covers phone recording, strict analysis/playback deadlines, hidden/recreated controls, title/follow state,
caption reveal, audio-queue failure, scoped file publication, UTF-8 title
truncation, selected default/custom work, remote-source retirement, Desktop
launch/Close/CPU raising, logging state/RNG equality and fresh-process file playback.
English `voice-analyser.ui` captions live in the pack catalog. Stored files
use existing body-45 banks. The [bank flow](../content/authentication.md#bank-administration-and-computer-logs)
now wires current-child playback and checked parent authorization through Desktop.
