# Initial dialling and acknowledgement

Historical implementation record: L1c8 [moves this flow into C++](cpp-initial-loading.md)
and retires the UI Lua API. Versioned contracts below describe the earlier slice.

M8a4 extends selected New User loading through the keypad, digit sequence,
central link and acknowledgement timer. It holds before the public-server/world
destination. Audio, preferences and profile/session writes remain absent.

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
| `ScriptLibrary::Script32` | `0x0805fce0` | Generates a new world, requests pickup audio and removes old UI. This destination is not implemented by this slice. |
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
current continuation consumes the timer and holds the view. It creates no world,
profile or successful public-server destination.

## Pack and ownership mapping

Base `0.10.0` adds `initial-loading-dialler-v1`, requiring the existing scene/
loading features. The same selected initial-loading behavior still exports
start/advance() -> nil. Runtime v10 records the added clock/presentation hosts;
script API 1/Lua/numeric patches are unchanged. No saved schema is introduced.
The acknowledgement catalog ID is `onboarding.loading.acknowledging`, with native
provenance and an authored pseudo-locale. Address/prefix/digit names are protocol
or resource identifiers, not translated prose. Retail raster labels stay in art.

[PhoneDialler](../../src/ui/phone_dialler.h) is copyable candidate presentation.
Show/set/hide decode/validate before successful nil publication alongside scene,
caption and wait commands. Failed calls discard the batch and retain accepted
widget state while cancelling selected work, with common feedback and no default
fallback. Retained control identities protect other registrations during removal.
Visible redial retains geometry/caption; hide/show creates fresh controls. The
view retains its images/textures. Return has priority above scene/widget art.

The [pack guide](../CONTENT_PACKS.md#implemented-m8a4-dialler-presentation) specifies
host signatures and bounds. Uptime exposes only the caller's uint32 tick during
an exported invocation. Prefixes are limited to 63 printable ASCII bytes, avoiding
native's 64-byte buffer assertion and separating protocol rendering from localized
catalog text. This API does not support Unicode network addresses. Square diagonal
coverage follows the source's two-row pen at x+1,y+1 through x+size-2,y+size-2,
with clipping and RGB 77,128,255. No native OpenGL raster parity is claimed.

The [source record](../source-revisions/2026-11-03-loading-dialler.json) compares
PhoneDialler, first-loading and button/highlight code at the clean inspected source
HEAD with the original inventory. Widget geometry/lifetime and diagonal sampling
retain source notices. No Common UI, App singleton, audio or world services are
imported. Policy/text are authored in the selected base Lua/catalogs.

## Checks and limits

The real frontend/controller contract now follows strict arrival/digit/ack timers,
all default prefixes/highlights including repeated digits and skipped zeroes,
the extra completion pass, widget removal, 800-ms caption and 900-ms equality.
It checks fresh reentry, Return during pending dialling and Exit, with disposable
profile bytes unchanged. The same Lua source is tested with empty and invalid
suffix numbers, plus wrapped-clock first eligibility and late updates.

Custom checks cover staging/rollback, duplicate/feature/range/prefix failures,
accepted-state retention after failed hide, missing/corrupt art, highlighted art, manual
key releases without editing, visible redial, hide/show identity replacement and diagonal pixels/
clipping. The pseudo acknowledgement passes catalog/reveal/layout/drawing. Existing
caption, source snapshot, glyph/layout and cancellation checks remain in the driver.
Installed/native results and captures are recorded in [historical slice log](../STATUS.md#historical-checks).

No digit/click/ring/pickup audio is implemented or audibly checked. Native world
creation and public-server handoff, persistence, whole-language typography,
Unicode address rendering and original-runtime timing/raster parity remain
unverified. Linux, Windows, arm64 macOS and remote CI execution remain untested.
