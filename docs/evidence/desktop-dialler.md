# Prepared gameplay dialler

The gameplay keypad shows one digit per eligible update. It reports completion
to [Desktop connection](desktop-connection.md), which owns the route.

## Native identity and source

Read-only Ghidra queries used the [Linux x86 reference](../../UPLINK-ARCHITECTURE.md#binary-and-resource-identities)
at saved revision `1792877132011:770c9b27:3` with no unsaved changes.
The local executable matched the recorded hash.
The native program was not run.

| Qualified Linux anchor | Address | Recovered contract |
| --- | --- | --- |
| PhoneDialler::PhoneDialler / DialNumber | 0x0807d640 / 0x0807d460 | Copy number, set index 0 and time boundary 0, register with App, create keypad. |
| PhoneDialler::Create | 0x0807d0a0 | Panel origin minus 10, size 120x140; nine 29x29 keys on a 36-pixel grid; number at origin+(0,108), size 101x15. Existing visible geometry is retained. |
| PhoneDialler::UpdateSpecial | 0x0807cfa0 | Update only when truncated elapsed time is greater than 109; return whether index is -1. |
| PhoneDialler::UpdateDisplay | 0x0807cc60 | Scan to at most one digit 1..9, skipping other bytes. Display prefix through that digit, highlight and play sounds/N.wav. At end on a later eligible update, call the declared continuation then mark finished. |
| PhoneDialler::Remove | 0x0807cff0 | Remove keypad controls and mark finished. |
| App::RegisterPhoneDialler / UnRegisterPhoneDialler | 0x0804cea0 / 0x0804cda0 | Retire the previous singleton; remove/destroy only the registered owner. |
| App::Update / Game::IsRunning | 0x0804dad0 / 0x0805a590 | Game update precedes dialler update; gameplay requires positive speed. Completion callback precedes unregister/removal. |
| WorldMapInterface::ConnectClick / AfterPhoneDialler | 0x08086ed0 / 0x08086e80 | Expanded-map connect collapses to compact, dials the target at (100,100), then connects the current live route. The callback ignores the dialled-number arguments. |
| SgPlaySound | 0x08173680 | Quarter sample gain, 32 of 128, with cached sample lookup and missing-file skip. |

UpdateSpecial assembly at 0x0807cfbb sets x87 rounding control to truncation,
FISTP converts elapsed time and CMP/JLE against 0x6d excludes equality. The
integer millisecond source adapter therefore uses elapsed >109. Its uint32
subtraction/wrap is preserved by the new Lua mask; this does not establish native
fractional-clock or signed-overflow behavior on a long-running process.

A trailing run of invalid bytes consumes an eligible update without changing the
caption or completing; the next eligible update completes. An empty number
completes at its first eligible update. A large elapsed gap consumes one valid
digit, not several. Pausing does not rebase the accepted time boundary. Source
Desktop updates the keypad after the other desktop components and skips it while
paused. Gameplay does not add onboarding's ringout/pickup/acknowledgement stages.

<a id="selected-policy-and-ownership"></a>

## Standalone ownership

The [desktop view](../../packs/hacker-elite/src/ui/screens/desktop_dialler.lua)
positions the [shared widget](../../packs/hacker-elite/src/ui/widgets/dialler.lua).
The retained Lua instance owns the cursor, completion decision, layout,
images, address prefixes, delay and digit cues. [DesktopDialler](../../src/ui/desktop_dialler.cpp) publishes the controls and
checks the timer. Pausing leaves the accepted boundary in place. The caller
consumes completion once and owns the connection or cancellation. Lost
controls cannot complete a connection.

<a id="checks-and-remaining-work"></a>

## Checks and limits

Authored fixtures cover timing equality and gaps, invalid input bytes,
pause/resume, wrap, registration lifetime and completion. They use synthetic
resources. See [Desktop connection](desktop-connection.md#checks-and-limits)
for the live route checks.
