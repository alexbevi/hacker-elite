# Gateway dialling and acknowledgement

L1c7 retires the historical gateway provider API. [C++ gateway connection](cpp-gateway-connection.md)
records current ownership and checks; boot remains separately selected.

M8b7b extends the selected gateway rule through the existing phone widget and
acknowledgement, originally holding at a pending completion request.
[M8b7c](gateway-completion.md) now supplies checked completion and retry. Session
startup and audio remain later work. The unchanged-checkpoint results below describe
the M8b7b checkpoint before that consumer landed.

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
| `ScriptLibrary::Script36` | `0x08060500` | Remove scene, disconnect/reset player connection, enter new remote location/page 5 and schedule Script40 after 100 ms. No pickup request or native completion-save operation here. These actions are deferred. |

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

The four-path [source record](../source-revisions/2026-11-03-gateway-dialling.json)
compares gateway, phone and test contracts with the immutable inventory at clean HEAD
`46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e`. No later completion writer/retry/session
work, Common service, global dialler registry or audio implementation is imported.
Existing [phone presentation](../../src/ui/phone_dialler.h), image decode, controls,
texture ownership and scoped LoadingSequence transactions are reused.

The same `org.hackerelite.base:onboarding.gateway-connection` behavior retains
start/advance() -> nil and null state schema. Its Lua rule owns address/index,
scanning, pace, acknowledgement geometry/timing, caption ID and completion intent.
C++ exposes the existing uptime/show/set/hide presentation, cache_dialler and
request_completion behind gateway-connection-dialler-v1. This requires the existing
gateway-connection-v1. The temporary request_dialler host and pending-dialler message
are removed. Defaults and custom providers use the same selected activation and
failure path; there is no default fallback.

PhoneDialler::preload retains all eighteen CPU images without controls. Its view's
prepare uploads those cached textures even while the widget is hidden. Default
startup caches the keypad alongside gateway art, before Frontend releases explanation.
Missing/corrupt future art therefore leaves Done retryable. A custom provider loads
only requested art and may suppress the scene without resources. Existing initial
loading keeps its public API and lazy show behavior.

`gateway.connection.acknowledging` is native text with an authored LTR pseudo entry.
`gateway.connection.completion-unavailable` is authored temporary feedback after the
strict acknowledgement delay. Network prefix text is ASCII protocol data, separate
from localizable prose. The [pack API](../CONTENT_PACKS.md#implemented-m8b7b-gateway-dialling)
defines bounds and publication order. Base 0.18.0/runtime v18 version these changes;
HEONBD01, Lua/numeric patches, script API 1 and dependency/toolchain pins stay fixed.
No automatic v17 identity conversion or playable restoration is supplied.

## Verification boundary

The gateway contract checks exact default prefixes/highlights, first-update behavior,
109/110-ms equality, delayed single steps and zero-uptime after wrap. It checks link
restoration/widget removal, 700-ms reveal, strict 3500-ms continuation, one completion
intent, cancellation, retained art after source removal and missing future keypad
retry before replacement. Custom cases check independent widget geometry/prefix,
French caption, transactional hide/request rollback, missing feature, retired host,
invalid prefix/digit/types, suppression and existing execution limits. Pseudo
acknowledgement draws through Unicode/fallback layout and cancels before completion. Initial-loading
checks exercise the shared presentation unchanged.

Frontend checks keep checkpoint bytes/stage and unrelated opaque storage unchanged
through pending completion and Return. Optional retail routes capture live dialling,
acknowledgement and complete pending feedback using installed ICU/base, Linux DEFCON
and macOS original-map resource layouts on the host. PROGRESS records actual commands
and results separately from configured CI. These checks do not establish native
runtime/raster/audio parity, other-platform execution or whole-language support.
