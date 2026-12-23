# Gateway dialling and acknowledgement

The [gateway sequence](gateway-connection.md) dials after arrival and requests
[checked completion](gateway-completion.md) after acknowledgement.

## Native evidence

Read-only manager status/instances/doctor, PID 9614's Uplink.rep handles and exact-path
metadata/options/function queries verify `/Users/alex/Uplink.gpr`, program
`/Linux/uplink.bin.x86`, x86:LE:32:default, gcc, base `0x08048000`, 6710 functions and
analyzed state. Imported SHA-256 is
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Saved revision `1792877132011:770c9b27:3` has no unsaved changes. Doctor retains the
known basename/exact-path mismatch. Exact address queries succeed; qualified-name
queries were rejected by the tool's address parser and were retried by address.
No Ghidra mutation or native executable run was performed.

| Anchor | Address | Recovered contract |
| --- | --- | --- |
| `ScriptLibrary::Script35` | `0x08060610` | After arrival, absent start_target creates PhoneDialler at 400,170 for 127.0.0.1, nextscene 2. |
| `PhoneDialler::DialNumber` | `0x0807d460` | Resets index and last-update to zero before registering and creating the widget. |
| `PhoneDialler::Create` | `0x0807d0a0` | Existing panel, nine keys/eighteen bitmaps and number geometry, guarded by visibility. |
| `PhoneDialler::UpdateSpecial` | `0x0807cfa0` | Elapsed time truncated to integer must be >109 ms. Reports index -1 as complete. |
| `PhoneDialler::UpdateDisplay` | `0x0807cc60` | Scan to one digit 1..9, display its original prefix, highlight and request its sound. At end, nextscene 2 calls Script93 before marking index -1. |
| `ScriptLibrary::Script93` | `0x0805cac0` | Restore diagonal from current key/lock geometry; reveal gateway acknowledgement over 700 ms; schedule Script36 after 3500 ms. No ringout request. |
| `App::Update` | `0x0804dad0` | Update the registered dialler, then unregister after completion. Callback effects precede widget teardown. |
| `ScriptLibrary::Script36` | `0x08060500` | Remove scene, disconnect/reset player connection, enter new remote location/page 5 and schedule Script40 after 100 ms. No pickup request or native completion-save operation here. |

UpdateSpecial disassembly sets truncation at `0x0807cfbb`, FISTP at `0x0807cfc4`,
then CMP/JLE at `0x0807cfcd`/`0x0807cfd0` excludes 109-ms equality. The existing
integer, wrap-safe session clock remains a deliberate extension to native clock
limitations. A delayed update advances once and begins its next wait at dispatch time.

For the default address, visible prefixes are 1, 12, 127, 127.0.0.1 and highlights
are one, two, seven, one. Zeroes and punctuation are skipped without dropping them
from the displayed prefix. A further eligible pass invokes acknowledgement. Normal
uptime consumes the first digit in the creation update; zero/low uptime waits until
>109. Script93 uses key x+8+width/2, y+8+height/2 and size lock.x-key.x-16. Default
geometry is 354,244,size104. The native acknowledgement wording is preserved exactly.

## Source and content mapping

Gateway dialling reuses [phone presentation](../../src/ui/phone_dialler.h),
decoded images, controls, texture ownership and scoped LoadingSequence preparation.

The [shared connection widget](../../packs/hacker-elite/src/ui/widgets/connection.lua)
scans the address supplied by the gateway screen. It retains the byte index in
the next timer state. [Sequence bindings](../content/runtime.md#connection-sequences)
stage the highlight, sound, acknowledgement and keypad removal.

PhoneDialler::preload retains all eighteen CPU images without controls. Its view's
prepare uploads those cached textures even while the widget is hidden. Default
startup caches the keypad alongside gateway art, before Frontend releases explanation.
Missing/corrupt future art therefore leaves Done retryable. A custom provider loads
only requested art and may suppress the scene without resources. Existing initial
loading prepares the keypad lazily on first display. The address prefix is
ASCII protocol data. The acknowledgement uses `gateway.connection.acknowledging`.

## Verification boundary

The gateway contract checks exact default prefixes/highlights, first-update behavior,
109/110-ms equality, delayed single steps and zero-uptime after wrap. It checks link
restoration/widget removal, 700-ms reveal, strict 3500-ms continuation, one completion
intent, cancellation, retained art after source removal and missing future keypad
retry before replacement. [Lua cases](../../tests/lua/ui/screens/connection_test.lua)
check both addresses, including punctuation and skipped zeros. The integration
test covers fallback captions and cancellation. These checks do not establish
native runtime, raster or audio parity.
