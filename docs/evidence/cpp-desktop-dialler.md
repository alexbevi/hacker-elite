# C++ Desktop dialler, L1d6

## Native identity and recovery

Read-only checks on 2026-11-07 identify `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default, gcc, base 0x08048000 and 6,710 analyzed
functions. Project/open-program metadata, Program Information and PID 9614's
Uplink.rep handles agree. Imported and on-disk SHA-256 match:
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Analysis is idle/analyzed; reads retain saved revision 1792877132011:770c9b27:3,
unsaved=false. Manager status/instances/doctor respond. Doctor retains its known
basename/qualified-path mismatch; exact-path MCP reads succeed. No repair,
annotation or native execution occurs.

| Fresh qualified native read | Recovered contract |
| --- | --- |
| PhoneDialler::PhoneDialler 0x0807d640 / DialNumber 0x0807d460 | Initialize storage, copy target/optional callback data, reset index and time boundary to zero, register and Create. |
| PhoneDialler::Create 0x0807d0a0 | Panel origin minus 10, size 120x140; nine 29x29 keys on a 36-pixel grid; number at origin+(0,108), size 101x15. |
| PhoneDialler::UpdateSpecial 0x0807cfa0 | Update only when truncated elapsed exceeds 109; report whether index is -1. |
| PhoneDialler::UpdateDisplay 0x0807cc60 | Scan to at most one digit 1..9, skipping other bytes. Highlight, display the prefix through that digit and play sounds/N.wav. End-of-number invokes the selected continuation before marking finished. An invalid tail consumes one eligible update without a display or completion. |
| PhoneDialler::Remove 0x0807cff0 | Remove keypad controls and mark finished. |
| App::RegisterPhoneDialler 0x0804cea0 / UnRegisterPhoneDialler 0x0804cda0 | Retire the previous singleton; unregister only the matching owner. |
| App::Update 0x0804dad0 / Game::IsRunning 0x0805a590 | Game update precedes dialler update; gameplay requires positive speed. Unregister follows completion. The separate onboarding menu exception is retained outside this owner. |
| WorldMapInterface::ConnectClick 0x08086ed0 / AfterPhoneDialler 0x08086e80 | Expanded Connect collapses to compact, dials the target at (100,100), then connects the live route; the continuation ignores dialled-number arguments. |
| SgPlaySound 0x08173680 | Look up/load cached samples on demand, skip missing data, use quarter sample gain (32 of 128) and play once. |

Fresh UpdateSpecial assembly sets x87 truncation at 0x0807cfbb, converts elapsed
with FISTP at 0x0807cfc4 and CMP/JLE against 0x6d at 0x0807cfcd/0x0807cfd0.
Equality is excluded. Existing caller uint32 milliseconds/wrapping subtraction
remain an adapter; fractional/native signed-overflow behavior is not established.
A large gap consumes one valid digit. Empty numbers complete at the first eligible
update. Pause retains the accepted boundary. Gameplay adds no onboarding ringout,
pickup or acknowledgement stages.

[The source comparison](../source-revisions/2026-11-07-cpp-desktop-dialler.json)
identifies unchanged phone_dialler.* and Desktop inputs at
46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. All 153 captured source hashes still match,
and the checkout stays clean. The shared presentation retains its GPL notice.
No implementation is copied. [Earlier evidence](desktop-dialler.md) remains the
historical Lua API/source mapping.

## C++ ownership and publication

DesktopDialler now owns fixed geometry, zero boundary, byte scan/index and strict
elapsed >109-ms cadence, prefix/highlight, quarter-gain digit cues and one-shot completion.
It borrows renderer/font/theme/manager/resources and receives the existing
cancellation token, without ContentSet or provider activation. Number/key/resource
identities remain protocol values; targets require at most 63 printable ASCII
bytes. There is no new display string/catalog key.

Shared PhoneDialler/View prepare candidate images, textures and captions. Start
uses a reversible registration scope and retains sibling interaction. Digit
updates retain control identities. The bounded sound queue prepares capacity
before presentation publishes; accepted state advances only after publication.
Nine preloads remain a standalone preparation choice. Native loads on demand.

Failure freezes the accepted keypad, clears undrained cues/completion and exposes
one error without retry. Renderer failures still propagate; allocation failure
is not fault-injected. Before update and completion delivery, registration checks
reject a lost owner and remove only its remaining controls. A foreign replacement
survives. This preserves the existing integrity extension instead of native's
missing-number late continuation. Explicit/external cancellation and destruction
remove owned controls and discard undelivered work.

Desktop supplies positive-speed gating, owns singleton replacement and consumes
completion once while controls remain registered. Actual live-route/permission
checks, destination preparation, connection publication and retirement remain
separate consumers. The dialler never mutates session state, RNG, game clock or files.
No persisted rule/provider schema is introduced.

desktop.dialler, desktop-dialler-v1, the module and start/advance/show/display/
complete/cache_sound/play_sound retire under base 0.80.0/runtime v80. Nineteen
modules remain: four game rules/data, thirteen pending C++ controllers/services
and two mixed cases. v79 sessions reject unchanged without conversion or save
wire/schema changes. Catalog-only changes preserve current gameplay identity.

## Verification boundary

The component contract retains geometry/pixels, zero/equality/large-gap timing,
skipped bytes/invalid tails, pause/resume, uint32 wrap, retained control identities,
completion-before-removal, cancellation, foreign/lost ownership, invalid protocol
inputs and missing assets. Pending cue overflow checks that caption/highlight,
controls and completion do not partially publish; undrained cues are discarded.
Cancelled construction and retired feature/target rejection replace obsolete
custom dialler cases.

Connection and quick-link tests use the real keypad instead of instant Lua
providers. They retain custom navigation/connection checks through that separate
API, including completion redial. Runtime ownership loss and missing-keypad assets
exercise genuine failures. Bank/finance checks retain their destination consumers.

[historical slice log](../STATUS.md#historical-checks) records exact builds, contracts, install/lifecycle
and old-session checks. Authored SDL events/pixels do not establish native runtime,
physical input/IME, audible output, full GL/font/fractional-time, whole-language
or other-platform parity. Recurring custom gameplay/save/reload acceptance remains
separate and open.
