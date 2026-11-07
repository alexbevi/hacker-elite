# Selected gateway boot

Historical implementation record: L1c9 [moves boot into C++](cpp-gateway-boot.md)
and retires its Lua API. Earlier versioned contracts remain below.

M9c2a implements one scoped OS download/check screen and its completion intent.
Frontend startup/session publication and bootComplete persistence/retry follow in
M9c2b. This split checks recovered presentation independently of storage handoff.

## Native evidence

Read-only manager status/instances/doctor, PID 9614's Uplink.rep handles, exact
project metadata and Program Information identify `/Users/alex/Uplink.gpr`,
program `/Linux/uplink.bin.x86`, x86:LE:32:default, gcc, base 0x08048000, analyzed
and 6710 functions. Imported and freshly hashed disk SHA-256 are
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Revision `1792877132011:770c9b27:3` is saved with no unsaved changes. Doctor still
reports its known basename/exact-path mismatch; exact MCP queries succeed.
No Ghidra mutation or native runtime execution was performed.

Fresh decompilation establishes these reachable steps:

| Function | Recovered contract |
| --- | --- |
| ScriptLibrary::Script36, 0x08060500 | Remove connection widgets; disconnect/reset, select blank remote page 5, schedule Script40 after 100 ms. Disconnection/home-route ownership was recovered in M9c1. |
| ScriptLibrary::Script40, 0x0805ff50 | First call creates title, empty percent caption with 0 % tooltip, one-space package caption and 0x15 bar at 190,210; resize to 200x15 over 5000 ms. Later calls sample width, format percent, select one of eighteen package bands and schedule another 100-ms sample. At 100%, retain the previous package and schedule Script41 after 500 ms. |
| ScriptLibrary::Script41, 0x0805f470 | First row removes download controls. Fourteen 400x15 rows appear at 20,130+20*i. Each later row adds [OK] at 450,130+20*(i-1) for its predecessor. Each row requests done.wav and another callback after 250 ms. The callback after row 13 only schedules Script42 for another 250 ms. There is no OK_13. |
| ScriptLibrary::Script42, 0x0805fd80 | Remove check/OK rows, ensure local interface visibility, set game_firsttime=0 and select remote page 6. Native code has no standalone session record or save-error UI here. |
| GciTimerFunc/GciMainLoop, 0x08176570/0x08176200 | Schedule relative to current SDL ticks; dispatch only when deadline < now, before idle. |
| EclRegisterResize/Animation, 0x08178810/0x08178450 | Snapshot current size/origin and store float32 size velocities; unchanged origin, millisecond duration. |
| EclUpdateAllAnimations, 0x08178a20 | Apply truncated elapsed-time displacement before completion, snap to target at completion. Animation updates follow timers through idle. |

Script40 disassembly at 0x0805ff83..0x0805ffad confirms width*100/200 with an x87
control-word change to truncation. Width/2 is equivalent for this 0..200 integer
bar. The global-communications band is 60..74%; the late-frame test intentionally
jumps from the first sample to 100% and keeps that earlier package caption.
Original capitalization and spelling are preserved, including the literal hardware
claims, Kernel Initilisation and Task-Manager you can read fast. They do not read
or change actual session hardware.

## Source and standalone mapping

The [five-path comparison](../source-revisions/2026-11-03-gateway-boot.json) records
clean source HEAD 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. GatewayBootInterface
provides the source screen, timers, bar/check geometry and engine-only Return to
login. ButtonAnimation supplies float32 velocity/truncated displacement. Controller
reads establish a separate session-open/save and desktop boundary. The C++ source
notice is retained. Source completion save/retry, Common/OSystem, desktop and audio
are excluded from this slice.

[GatewayBoot](../../src/ui/gateway_boot.h) owns a transient selected behavior, timer,
presentation, controls and messages. Fonts/content outlive it; view caches borrow
renderer/fonts. the former session.boot module
is selected through ContentSet exactly like replacements. It owns recovered delay,
threshold and row policy; `boot.*` catalogs own the wording. C++ owns bounded hosts,
geometry, formatting/layout, resize mechanism and scoped callback lifetime. New Text
presentation preserves the small-font native baseline/default text colour.

The [public API](../CONTENT_PACKS.md#implemented-m9c2a-gateway-boot) stages one
presentation or completion effect per exported invocation, plus an optional wait.
Preparation resolves authorized selected-provider/dependency text, checks typed
percent formatting and localized layout before publication. Invalid scripts/results
or host requests discard staged changes and stop timer/resize, keeping the preceding
accepted frame, error feedback and Return. There is no default fallback. Blank
captions are structural spaces, not a second player-string path. Custom providers
may suppress or replace the sequence through the same hosts.

Completion freezes work and emits one intent, retaining the check rows. The screen
has no GameSession pointer or filesystem capability. It cannot set bootComplete,
rerun initial delivery or advance RNG/date. The session owner must persist its
checked completion before releasing the screen. No phase is serialized. Unfinished
boot will restart on later selection once frontend routing is integrated.

Base 0.21.0/runtime v21 identify the added behavior/host contract. Script API 1,
Lua 5.5.1 and its numeric patches, toolchains/dependencies and both wire formats
are unchanged. Gameplay fingerprints change, so v20 checkpoints fail compatibility
until an explicit migration exists. Catalog-only changes remain compatible.
The [pack inventory](../../packs/org.hackerelite.base/provenance/gateway-boot.json)
records native strings and the integer percent-pattern adaptation.

## Verification boundary

Focused synthetic checks cover strict/equality/wrapping deadlines, previous-frame
sampling, all eighteen package bands, late-frame retention, fourteen rows and
prior-row OK order, final delays and a one-time completion intent. They render
through SDL with an original font and exercise custom French keys/typed formatting,
suppressed defaults, host/feature/export failures, invocation budgets, invalid
layout/glyphs, staged rollback, Return and cancellation. Session/open/storage checks
remain independent prerequisites. Tests read no retail assets or personal saves.

Local toolchain/platform results and exact commands are in
[PROGRESS.md](../../PROGRESS.md). CI also runs this contract against installed
base/ICU data using its built harness; that harness is not installed as a product.
Configured Linux/GCC and Windows/MSVC jobs are not execution results. This slice
establishes selected presentation, not native raster/audio/runtime parity, completed
onboarding startup or desktop gameplay. done.wav is intentionally pending M10;
there is no fabricated audio-success callback or extra audio owner.
