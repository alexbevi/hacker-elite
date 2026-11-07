# M10d4b gateway and boot sounds

Historical implementation record: L1c7 and L1c9 move connection/boot cues into C++.
[The current boot record](cpp-gateway-boot.md) supersedes these Lua sound grants.

L1c7 retires the historical gateway provider API. [C++ gateway connection](cpp-gateway-connection.md)
records current ownership and checks; boot remains separately selected.

Selected gateway/boot Lua now requests native one-shot cues through the shared
sound command transport. C++ publishes successful requests, prepares resources
and plays them through the existing fifteen voices. This adds no game state,
new display text or persisted audio options.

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

[The four-path source record](../source-revisions/2026-11-04-gateway-sounds.json)
compares clean source HEAD 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e against the
original working-tree inventory. GatewayConnectionInterface requests reverse,
arrival and accepted digits, with silent acknowledgement. GatewayBootInterface
requests done after registering a row; save retry calls completion without
rerunning checks. No ScummVM mixer/controller implementation is copied.

Source preloads all effects at startup. Standalone preloads eleven gateway keys
on accepted connection entry and done on boot entry. Native failed loads may
retry; the existing standalone executor attempts unavailable keys once per owner.
The supported session publication/save model remains unchanged rather than
moving native world/interface operations into Lua sound hosts.

## Selected content and lifetime

The existing providers remain org.hackerelite.base:onboarding.gateway-connection
and org.hackerelite.base:session.boot. Each retains transient start/advance() ->
nil exports. Features gateway-connection-sounds-v1 and gateway-boot-sounds-v1
require their respective context features and grant cache_sound(string) -> nil
and play_sound(string, number) -> nil only in that context. Merely declaring
initial-loading-sounds-v1 does not grant either context these hosts.

Lua owns keys, gain and cue timing. SoundCommandQueue centralizes the shared
16-command invocation and 64-command pending limits. It reserves before UI
publication and appends after success. Validation, export failure, queue overflow,
script error or cancellation drops undrained requests. Loading completion/failure
also clears queued requests before retained retry. Keys/gains and unavailable/
no-voice outcomes follow the [existing sound contract](../CONTENT_PACKS.md#implemented-m10d4a-initial-connection-sounds).
No host performs resource or device I/O inside Lua.

Frontend checks Return before draining connection/boot requests, then consumes
completion/save intents. Entry preloads for a connection run only after it is
installed. A prepared boot screen holds commands through preflight draw and
session save. Only the installed boot's next service pass executes them; no
candidate produces audio on failed preparation or publication. Recreating a
candidate on retry does not replay its discarded commands. Completion requests
freeze Lua, so retrying desktop preparation/save cannot replay accepted sounds.
Restoring an already completed session constructs Desktop directly and requests
no boot cues. Active one-shots remain owned by shared output across handoff.

Base 0.35.0/runtime org.hackerelite.lua-5.5.1.v35 add these context grants.
The resolved base gameplay SHA-256 is
`24989e0d09df63923616db60dec6d76fde8375b991eba1a280e1296b75412a34`.
API 1, save wire versions and catalog compatibility stay fixed. Previous gameplay
records reject read-only. No persistent sound queue or provider state is added.
[Base provenance](../../packs/org.hackerelite.base/provenance/gateway-sounds.json)
records the policy/mechanism mapping.

## Checks and limits

The [synthetic driver](../../tests/gateway_sounds.py) supplies authored WAVs,
frontend resources and replacement packs. Its [contract](../../tests/gateway_sounds.cpp)
checks default preload/cue order, gains, timer equality, repeated departure,
the exact-640 branch, digit filtering and fourteen boot rows with silent terminal
phases. Independent replacements check custom/silent behavior, feature denial,
invalid input/results, module-time calls, bounded queues, rollback and cancellation.

Frontend checks use the shared SDL dummy output. They verify gateway cues and
handoff, prepared boot silence on a rejected save, explicit publication retry,
completion-save retry without replay and queued Return cancellation. POSIX write
limits fail an actual first save after boot preparation; the Windows branch uses
an occupied slot and checks earlier rejection. Installed shell startup/close is
separate from the contract's direct Frontend navigation. [Progress](../../PROGRESS.md)
records exact executed commands and platforms.

Physical/listening, native sample/mix/latency parity, scheduling under sustained
stalls and other OS execution remain unverified. Other UI sound consumers and
persisted volume/mute settings remain later M10 slices.
