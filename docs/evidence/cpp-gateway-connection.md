# C++ gateway connection

L1c7 moves onboarding.gateway-connection into LoadingSequence's Gateway kind.
C++ owns scene phases, captions, dialling, cue requests and completion intent.
Initial loading retains its separate legacy Lua API. Frontend still owns checked
completion/session publication and retry; no game initialization moves here.

## Native and source evidence

Fresh read-only manager status/instances and exact-program queries identify
/Users/alex/Uplink.gpr and /Linux/uplink.bin.x86, x86:LE:32:default/gcc,
base 0x08048000, analyzed=true and 6710 functions. PID 9614 holds Uplink.rep.
Imported and physical binary SHA-256 match:
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Doctor has the known basename/qualified-program mismatch; exact-path reads succeed.
Fresh functions retain revision 1792877132011:770c9b27:3, unsaved=false.
No Ghidra mutation or native execution.

| Fresh anchor | Contract preserved |
| --- | --- |
| DialogScreenInterface::ScriptButtonClick 0x08098820 | Run Script34 before creating page 6. Its missing-status disconnect caption stays invisible. |
| ScriptLibrary::Script34 0x0805f940 | Local/key/lock/link geometry, strict 800-ms disconnect wait, diagonal removal and 600-ms departure wait. |
| ScriptLibrary::Script35 0x08060610 | Previous target sample x<640 repeats departure, x>640 arrives, equality stops scheduling. Dynamic lock-link destination uses current x+200+width. Movements last 500 ms; continuations wait 1000 ms. Arrival creates the 127.0.0.1 dialler at 400,170. |
| GciMainLoop 0x08176200 / GciTimerFunc 0x08176570 | Strict deadline expiry precedes idle movement. New waits begin at dispatch time. |
| PhoneDialler::DialNumber 0x0807d460 | Reset index and last-update to zero before registration/create. |
| PhoneDialler::UpdateSpecial 0x0807cfa0 | Truncated elapsed milliseconds must exceed 109. Fresh x87 control-word/FISTP and CMP/JLE at 0x0807cfbb/0x0807cfc4/0x0807cfcd/0x0807cfd0 confirm the boundary. |
| PhoneDialler::UpdateDisplay 0x0807cc60 | Scan one 1..9 digit, keep skipped bytes in the displayed prefix, request its cue. An extra eligible pass calls Script93 before marking completion. |
| ScriptLibrary::Script93 0x0805cac0 | Restore the diagonal from current key/lock bounds, reveal acknowledgement over 700 ms and wait 3500 ms. No ringout/pickup. |
| SgPlaySound 0x08173680 | Filename cache, failed-load skip, gain 32/128 and zero loops. |

The two English status catalogs match Script35/93 wording. Prefixes remain
1, 12, 127 and 127.0.0.1 with cues 1,2,7,1. Normal uptime consumes the first digit
when the widget appears; low/wrapped uptime waits until >109. Delayed updates
advance once. [Earlier movement](gateway-connection.md), [dialling](gateway-dialling.md)
and [sound](gateway-sounds.md) evidence retain geometry and resource boundaries.
The integer wrap-safe clock remains the existing standalone extension.

[Source inputs](../source-revisions/2026-11-07-cpp-gateway-connection.json) remain
unchanged since recovery. Source HEAD/status and all 153 captured hashes match
the starting snapshot. No source implementation is imported. Native repeated
movement still differs from the source's fixed lock-link x=682.

## Ownership and compatibility

LoadingSequence's Gateway path creates no VM/provider. Its named C++ phases use
the existing copy-before-publication scene/dialler/caption/sound transaction,
strict timer-before-movement update and rendering. Entry caches future gateway
and eighteen keypad images before the candidate view uploads them; failure keeps
the explanation/checkpoint. Fixed two base-qualified gateway.connection.* status
IDs resolve through catalogs. Translation contributions change text, not controls,
address, phases or timing. Later layout/glyph failure discards staged movement,
link/widget changes and cues, retaining accepted controls and common Return/error
feedback. Cancellation clears pending intents/commands; checked completion or
failure freezes choreography without replay on retry.

C++ queues eleven entry preloads, departure/arrival cues and digit cues at 0.25.
Existing Frontend sound execution, once-per-owner failed-resource handling,
Return-before-drain and completion/save ordering remain. Neither acknowledgement
nor completion requests a sound. This does not implement native Script36's world
mutation or move game rules/storage into this controller.

The behavior/module and gateway-connection-v1, gateway-connection-dialler-v1 and
gateway-connection-sounds-v1 retire with their gateway-only hosts. Initial loading
still exposes its independently gated hosts. Base 0.72.0/runtime v72 leave 27
behaviors/modules. Prior v71 identities reject unchanged; no converter or wire/
schema change. Catalog-only changes retain gameplay identity.

## Checks and limits

The connection contract retains default geometry, strict/equality/rollover waits,
late/repeated/exact-640 movement, art lifetime/layering, digits, acknowledgement,
completion, cancellation and Frontend publication/retry. New French catalogs and
late-caption failures cover translation identity and retained controls/cue rollback.
Retired feature/target fixtures replace obsolete UI customization tests.

Downstream tests start onboarding one connection duration earlier and drive the
real connection across uint32 rollover. Boot, autosave and session clocks reach
the destination test's epoch together. Audio setup clears earlier voices before
completion so prepared/failed destination cue checks remain observable. The
connection and default Frontend sound contracts separately use uninterrupted
monotonic timelines. No runtime test shortcut or replacement provider is added.
[historical slice log](../STATUS.md#historical-checks) records executed checks, install and compatibility.

Synthetic checks do not prove native interactive/full-retail or audible parity,
physical input, other platforms or complete localized journeys. Recurring custom
gameplay/save/reload acceptance remains open.
