# Prepared gameplay dialler

Historical API. [L1d6](cpp-desktop-dialler.md) records current C++ ownership,
retirement and checks.

M11b3b1 supplies the selected keypad owner needed by Desktop connection routing.
It reuses PhoneDialler presentation, with its own gameplay Lua policy and a
one-shot completion intent. It does not connect a host or change Desktop yet.

## Native identity and source

Fresh read-only Ghidra reads identify Uplink, /Users/alex/Uplink.gpr, exact program
/Linux/uplink.bin.x86, x86:LE:32:default/gcc, base 0x08048000, 6,710 analyzed
functions and idle analysis. Imported options and disk bytes identify SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d` at
/Users/alex/Downloads/gog_uplink_hacker_elite_2.0.0.4-extracted/data/noarch/game/uplink.bin.x86.
Reads use saved revision 1792877132011:770c9b27:3, unsaved false. Manager status/
instances/doctor were checked. Doctor retains the known basename/qualified-name
mismatch; exact MCP metadata identifies the open program. No native execution,
annotations or input changes were performed.

The source remains clean at 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e.
[The source record](../source-revisions/2026-11-04-desktop-dialler.json) preserves
the initial inventory and identifies phone_dialler.* and Desktop reference bytes.
The widget matches the initial inventory and was already migrated for onboarding.
Its notice remains. The new owner, public script surface and synthetic fixtures
are authored here; no Common, AudioManager or App singleton is imported.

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

## Selected policy and ownership

The new transient org.hackerelite.base:desktop.dialler behavior declares
`desktop-dialler-v1`. start(number) and advance(now_ms) return nil. Default Lua
owns the zero boundary, index, >109 threshold, ASCII scan, prefix/digit choice,
quarter-gain digit resource and completion. It requests the native (100,100)
origin and nine optional cache commands. Preloading is a standalone preparation
choice; native opens/caches each sample on demand. No default policy is repeated
in C++. Custom providers may change pacing, geometry, prefix, cue or completion
through the same public hosts. A silent advance remains silent without fallback.

DesktopDialler borrows renderer/content/font/theme/manager/resources on the owner
thread. It checks printable ASCII protocol inputs up to the native 63-byte prefix
bound. Its constructor validates exports/transient state, activates via ContentSet,
prepares images/textures and publishes registrations only after a typed successful
start. Start must show exactly one keypad. A reversible registration scope restores
siblings on failure. The reused PhoneDialler checks foreign IDs before mutation
and allocates a copied caption before changing existing controls. Display updates
retain the same controls/highlight identities; there is no native UI compatibility
layer or second digit scanner in C++.

Each exported call stages presentation, bounded sound commands and at most one
display/completion. Invalid hosts/results, script/budget failures and queue limits
discard that call and cancel once. Runtime failure freezes the accepted keypad,
clears all undrained cues and exposes one error; it does not retry/fall back.
A later renderer failure propagates to the caller and is not a rollback guarantee.
Allocation failure is not fault-injected.

The caller supplies the positive-speed gate. Paused updates do not call Lua or
advance its boundary. Completion is delivered once while the controls remain
registered; the caller must route before retiring the owner. Completion stops the
VM, so later updates cannot replay. Explicit/external cancellation and destruction
remove only owned controls and discard undrained cues/completion. Ownership is
checked before advance and again before completion delivery. Unexpected registration
loss fails without treating it as a successful connection; foreign replacement
controls remain untouched. This rejects a lifetime violation rather
than using native missing-number completion as a late routing callback.

The standard sound queue limits are 16 per call and 64 pending. Commands publish
after presentation, and the caller must drain them through existing playback.
There is no session/RNG/storage reference or new persisted schema/string ID.
Base 0.41.0/runtime org.hackerelite.lua-5.5.1.v41 record the added behavior/hosts;
API 1, Lua/numeric patches and save wire formats stay fixed. Prior gameplay
identities reject read-only; catalog-only edits remain compatible.

## Checks and remaining work

Authored fixtures exercise default geometry/pixels, equality/large gaps, skipped
bytes/invalid tails, pause/resume, uint32 wrap, callback-before-removal intent,
retained controls, cancellation, missing ownership/assets and foreign conflicts.
Custom, silent and immediate providers are separate from default behavior.
Provider errors, host scope/types/ranges, queue bounds and failed completion
check discarded changes and no retries. Existing initial/gateway loading checks
cover the shared presentation. Exact build/install/results are in
[historical slice log](../STATUS.md#historical-checks).

This prepared owner is not wired into normal Desktop events, audio draining or
session routing yet. Singleton replacement, remote-page preservation, supported
public-server destination composition, live-route recheck, connection publication
and teardown/logoff integration belong to M11b3b2. Native log/trace/security/LAN/
account effects remain unmodeled. No retail assets are tracked or needed by the
public tests. These checks do not prove native execution, physical input/audio,
exact font/GL parity or Linux/Windows acceptance.
