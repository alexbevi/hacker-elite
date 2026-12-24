# Gateway and boot sounds

The [gateway view](../../packs/hacker-elite/src/ui/screens/gateway_connection.lua)
requests connection sounds. The [boot view](../../packs/hacker-elite/src/ui/screens/gateway_boot.lua)
requests one cue per [system check](gateway-boot.md).

## Native and source evidence

Read-only checks on 2026-11-04 verified live project /Users/alex/Uplink.gpr and
program /Linux/uplink.bin.x86, x86:LE:32:default, gcc, base 0x08048000,
6,710 functions, analyzed and idle. Imported and freshly hashed disk SHA-256
both equal `ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Manager status/instances/doctor were checked. Doctor reports a basename versus
qualified-program mismatch; explicit MCP project, metadata, options and analysis
identify the actual program. PID 9614 holds Uplink.rep files. Fresh function
reads report saved revision 1792877132011:770c9b27:3 without unsaved changes.
No annotation changes or native executable execution were performed.

| Native function | Recovered sound contract |
| --- | --- |
| ScriptLibrary::Script34 0x0805f940 | Initial disconnect setup and central-link removal are silent. |
| ScriptLibrary::Script35 0x08060610 | Target x <640 registers departure movement, requests sounds/newmailreverse.wav and reschedules in 1,000 ms. A repeated departure requests again. Target x >640 replaces/sends back gateway art, registers arrival movement and requests sounds/newmail.wav before its next 1,000-ms timer. At exactly 640 neither branch requests a sound or timer. With no target it creates the 127.0.0.1 dialler, next-scene mode 2. |
| PhoneDialler::UpdateDisplay 0x0807cc60 | Each accepted 1..9 byte sets highlight/prefix and requests sounds/N.wav. Zeros/separators are skipped; 127.0.0.1 requests 1,2,7,1. The extra completion pass dispatches Script93. |
| ScriptLibrary::Script93 0x0805cac0 | Registers the diagonal link, acknowledgement caption and 3,500-ms timer. No ringout or pickup. |
| ScriptLibrary::Script36 0x08060500 | Removes connection art, resets/disconnects the connection, enters gateway boot and schedules Script40 in 100 ms. No sound. |
| ScriptLibrary::Script40 0x0805ff50 | Download creation/progress and its 500-ms transition into checks are silent. |
| ScriptLibrary::Script41 0x0805f470 | Registers each of fourteen check rows, then requests sounds/done.wav and a 250-ms continuation. Once row 13 exists it schedules Script42 in 250 ms without another cue. |
| ScriptLibrary::Script42 0x0805fd80 | Removes checks, prepares the local interface, clears game_firsttime and enters Started. No completion cue. |
| SgPlaySound 0x08173680 | Filename cache, failed-load skip, chunk gain 32/128 and zero loops. The bool argument is unused. |

The existing [dialler evidence](loading-sounds.md#native-and-source-evidence)
records fresh DialNumber/UpdateSpecial reads and x87 truncation disassembly for
the strict >109-ms gate. This slice retains that cadence and the existing
presentation timer/order model. It does not claim device latency or native
interleaving within UI publication.

Gateway connection requests departure, arrival and accepted-digit cues, with
silent acknowledgement. Boot requests done after registering a row. Retrying
completion storage does not rerun checks or replay their cues.

Source preloads all effects at startup. Standalone preloads eleven gateway keys
on accepted connection entry and done on boot entry. Native failed loads may
retry; the existing standalone executor attempts unavailable keys once per owner.
The supported session publication/save model remains unchanged rather than
moving native world/interface operations into Lua sound hosts.

## Selected content and lifetime

The [connection sequence](../content/runtime.md#connection-sequences) stages
commands in the [sound queue](../../src/audio/sound_command.h) with its visual
changes. Validation failure or cancellation drops undrained commands.

Frontend checks Return before draining connection/boot requests, then consumes
completion/save intents. Entry preloads for a connection run only after it is
installed. A prepared boot screen holds commands through preflight draw and
session save. Only the installed boot's next service pass executes them; no
candidate produces audio on failed preparation or publication. Recreating a
candidate on retry does not replay its discarded commands. Completion requests
freeze the sequence, so retrying desktop preparation/save cannot replay accepted sounds.
Restoring an already completed session constructs Desktop directly and requests
no boot cues. Active one-shots remain owned by shared output across handoff.

Storage retries retain the accepted presentation without persisting an audio queue.

## Checks and limits

The [synthetic driver](../../tests/gateway_sounds.py) supplies authored WAVs,
frontend resources and replacement packs. Its [contract](../../tests/gateway_sounds.cpp)
checks default preload/cue order, gains, timer equality, repeated departure,
the exact-640 branch, digit filtering and fourteen boot rows with silent terminal
phases.

Frontend checks use the shared SDL dummy output. They verify gateway cues and
handoff, prepared boot silence on a rejected save, explicit publication retry,
completion-save retry without replay and queued Return cancellation. A
[replacement entry](../../tests/fixtures/view-packs/detour/src/app/main.lua)
returns to Membership from connection and boot. Both exits drop undrained
cues and release the live session without advancing the saved checkpoint.
POSIX write limits fail an actual first save after boot preparation. The
Windows branch uses an occupied slot and checks earlier rejection. Installed shell startup/close is
separate from the contract's direct Frontend navigation.

Physical/listening, native sample/mix/latency parity, scheduling under sustained
stalls and other OS execution remain unverified.
