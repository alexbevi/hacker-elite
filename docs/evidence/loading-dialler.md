# Initial dialling and acknowledgement

[Initial loading](initial-loading.md) shares [dialling](gateway-dialling.md)
with the gateway connection.

## Native evidence

Read-only queries verified `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default, gcc, base `0x08048000`, 6,710 analyzed
functions and imported SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Saved revision `1792877132011:770c9b27:3` has no unsaved changes. Manager status
and instances responded. Doctor retains its known basename/path mismatch;
exact-path metadata/options/function queries verified identity and behavior.
The retail resource executable hash matches. No Ghidra mutation was made.

| Native anchor | Address | Adopted observation |
| --- | --- | --- |
| `PhoneDialler::DialNumber` | `0x0807d460` | Owns number/optional argument, resets byte index and last update to zero, registers with App and calls Create. |
| `PhoneDialler::Create` | `0x0807d0a0` | Visible guard; panel, nine keys, eighteen image choices and number geometry below. |
| `PhoneDialler::UpdateSpecial` | `0x0807cfa0` | Calls UpdateDisplay only when truncated elapsed time is strictly greater than 109 ms; reports index -1 as completion. |
| `PhoneDialler::UpdateDisplay` | `0x0807cc60` | Skips bytes outside 1..9, selects a key, displays original prefix and requests digit audio. Completion runs next-scene callback before marking index -1; updates last time. |
| `button_assignbitmaps`, four arguments | `0x08053400` | Loads normal/highlighted/pressed TIFFs, sets alpha 0.85 and registers ordinary image drawing. Standalone shares immutable highlighted/pressed bytes. |
| `PhoneDialler::Remove` | `0x0807cff0` | Removes exactly its eleven controls when visible and resets index. |
| `App::RegisterPhoneDialler` / `UnRegisterPhoneDialler` | `0x0804cea0` / `0x0804cda0` | Replaces one global dialler; unregister checks identity, removes controls, destroys owner and clears pointer. Standalone uses screen ownership instead. |
| `App::Update` | `0x0804dad0` | Updates dialler in screen 3, then unregisters only after UpdateSpecial reports completion. |
| `ScriptLibrary::Script92` | `0x0805cc80` | Creates central connection, reveals acknowledgement over 800 ms, requests ringout and schedules Script32 after 900 ms. |
| `ScriptLibrary::Script32` | `0x0805fce0` | Generates a new world, requests pickup audio and removes old UI. |
| `ScriptLibrary::DrawConnection` | `0x08061560` | Clipped width-2 down-right GL_LINES for the square central link. |
| `LocalInterfaceScreen::BackgroundDraw` | `0x0807a570` | Theme panel gradient and border. |

UpdateSpecial disassembly at `0x0807cfbb` sets rounding control to truncation,
FISTP at `0x0807cfc4` converts elapsed time, then CMP/JLE at `0x0807cfcd`/
`0x0807cfd0` excludes equality with 0x6d. The implementation uses supplied integer
milliseconds and the existing strict, wrap-safe timer contract. Native's absolute
clock/wrap limitations are not reproduced.

## Default sequence and presentation

After the server-arrival 800-ms timer, default Lua creates the widget at 400,170.
The panel is 390,160,120x140. Keys one through nine are 29x29 with 36-pixel spacing;
the number control is 400,278,101x15. The panel has no mouse callbacks; keys and
number keep default hover/press/release behavior without number editing. Normal
art uses `dialler/NAME.tif`; highlighted and pressed use `dialler/NAME_h.tif`.
Standalone uses existing graphics resource prefix, TIFF decode, 0.85 alpha
preparation and opaque RGB draw. Panel/number reuse theme and clipped text services.

Lua owns `234.773.0.666` and its byte index. First eligibility is relative to
uptime zero, so normal creation consumes `2` in the same update. At low uptime it
waits until >109. Later eligible calls scan to one digit 1..9 or end, include
skipped zeroes/punctuation in the displayed prefix and highlight that key. A
delayed call advances once. Repeated digits still request display operations.
Trailing invalid bytes consume a pass without replacing the prefix, requiring
another eligible pass to complete. Empty input completes on its first eligible
call. There is no C++ digit clock, scanning loop or duplicate progression rule.

On completion, default Lua adds the central square at 354,244,104x104. Script92
derives this from the key/lock geometry. It reveals
`Awaiting connection acknowledgment from UPLINK...` over 800 ms and schedules a
strict 900-ms continuation, then hides the widget. Candidate publication orders
scene/caption/timer before removal, matching callback-before-unregister. The
continuation requests the public server and plays the pickup cue.

## Pack and ownership mapping

The [Lua widget](../../packs/hacker-elite/src/ui/widgets/dialler.lua)
scans one eligible digit per callback. The initial view selects the address
and `onboarding.loading.acknowledging` message.

The [button group](../../src/ui/button_group.h) stages layout and input changes.
Show, highlight and hide publish alongside scene,
caption and wait commands. Failed calls discard the batch and retain accepted
widget state while cancelling selected work, with common feedback and no default
fallback. Retained control identities protect other registrations during removal.
Showing a visible group preserves geometry and caption. Reopening a hidden group registers fresh controls. The
view retains its images/textures. Return has priority above scene/widget art.

The [group API](../content/runtime.md#button-groups) restricts prefixes
to printable ASCII, respecting the native 64-byte buffer. Square diagonal
coverage follows the source's two-row pen at x+1,y+1 through x+size-2,y+size-2,
with clipping and RGB 77,128,255. No native OpenGL raster parity is claimed.

## Checks and limits

The frontend contract follows strict arrival, digit and acknowledgement timers,
key highlights including repeated digits,
the extra completion pass, widget removal, 800-ms caption and 900-ms equality.
It checks fresh reentry, Return during pending dialling and Exit, with disposable
profile bytes unchanged. [Lua tests](../../tests/lua/ui/screens/connection_test.lua)
check the prefixes and sound choices. See [loading sounds](loading-sounds.md)
for the audio verification boundary. Native runtime parity remains unverified.
