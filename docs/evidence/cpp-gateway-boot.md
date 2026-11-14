# C++ gateway boot (L1c9)

## Recovery and boundary

Read-only checks on 2026-11-07 identify `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default, gcc, base 0x08048000 and 6,710 analyzed
functions. Project/open-program metadata, Program Information and PID 9614's
Uplink.rep handles agree. Imported and disk SHA-256 match:
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Function reads report saved revision 1792877132011:770c9b27:3, unsaved=false.
Manager status/instances/doctor respond; doctor retains the known basename/path
mismatch while exact-path MCP calls succeed. No Ghidra mutation or native run.

| Fresh native anchor | Contract |
| --- | --- |
| ScriptLibrary::Script36 0x08060500 | Remove connection controls, disconnect/reset and run blank remote page 5; schedule Script40 after 100 ms. Existing session/connection owners retain world effects. |
| ScriptLibrary::Script40 0x0805ff50 | Create title, empty percent caption/0 % tooltip, space package caption and bar at 190,210,0x15. Resize to 200x15 over 5000 ms. Poll every strict 100 ms using the previous frame's integer width. Eighteen package bands; communications covers 60..74%. At 100%, retain the previous package and wait 500 ms. |
| ScriptLibrary::Script41 0x0805f470 | First row removes download controls. Fourteen rows at 20,130+20*i,400x15; each later row adds the predecessor's OK at 450,130+20*(i-1),30x15. Request done.wav and wait 250 ms for each row. The next callback only schedules Script42 after another 250 ms; no OK_13. |
| ScriptLibrary::Script42 0x0805fd80 | Remove checks, ensure local UI, clear game_firsttime and run remote page 6. Native has no standalone save/error UI. |
| GciTimerFunc 0x08176570 / GciMainLoop 0x08176200 | Dispatch tick+delay, strict deadline < now after input and before idle animation. |
| EclRegisterResize 0x08178810 | Keep current origin and delegate to animation registration with new extents. Earlier animation recovery establishes stored float32 velocity and truncated displacement. |
| SgPlaySound 0x08173680 | Filename cache, failed-load skip, gain 32/128 and zero loops. |

Fresh Script40 disassembly uses x87 rounding bits 0xc at 0x0805ff9e and FISTP
at 0x0805ffa7 before reading the percent at 0x0805ffad. Width*100/200 truncation
is equivalent to width/2 for the retained 0..200 bar. Hardware claims and native
spelling remain catalog text; they do not inspect or mutate session hardware.
[The original boot record](gateway-boot.md) preserves the earlier animation and
string recovery. [The source comparison](../source-revisions/2026-11-07-cpp-gateway-boot.json)
records the unchanged implementation inputs, including source save/retry and
Return extensions. No source implementation is imported.

## C++ owner and content

GatewayBoot now owns the fixed phases and catalog IDs, with no VM or provider
lookup. It samples progress before resizing, advances one callback per update,
starts new waits at actual dispatch and emits completion once. It retains rows
until Frontend prepares Desktop and saves bootComplete. Retry repeats checked
publication without replaying animation/audio. The screen has no GameSession or
filesystem capability; no native world mutation or new game rule moves here.

The first download title, typed zero-percent tooltip and download tooltip
preflight before candidate publication. This is a standalone preparation choice:
a late-discovered unusable first frame must not install a new session. The blank
100-ms phase remains visible; preparation does not publish download controls or
backdate their resize. Prepared-clock rebasing remains allocation-free and does
not advance phases. Later package/check captions still prepare at their phase.
A failure discards staged rows/audio, freezes the accepted frame and retains
feedback and Return. Cancellation/destruction prevents subsequent work and cues.

The fixed boot.* catalogs and shared Return text remain localizable through
catalog contributions. Percent uses the typed integer argument `percent`.
Translations retain gameplay identity and cannot replace boot timing, thresholds,
rows, cues or navigation. session.boot, gateway-boot-v1 and gateway-boot-sounds-v1
retire under base 0.74.0/runtime v74. Twenty-five behaviors/modules remain: four
game rules/data, nineteen pending C++ controllers/services and two mixed cases.
v73 sessions reject unchanged without conversion or a wire/schema change.

## Checks and limits

The default contract retains equality/late/rollover timing, prepared rebasing,
previous-frame samples, all eighteen bands, fourteen rows/OK ordering, terminal
delays, pixels, Return and cancellation. French captions/typed percent, retained
catalog data, first-frame rejection and late package/check rollback replace the
old custom-UI tests. Retired feature/target fixtures check API removal separately.

Dependent fixtures execute the real boot; earlier prelude times preserve their
Desktop epoch while all clocks advance together across uint32 rollover. The
first blank-phase sample is deliberately late because publication adds measured
preparation/save time. Phase assertions prevent a delayed start from looking like
a completed prelude; direct tests retain exact deadline checks. Audio
checks clear earlier voices immediately before completion so publication/retry
cues remain observable. Default cue order/gain and cancellation are checked
separately. No runtime shortcut or test-only boot API is introduced.

[historical slice log](../STATUS.md#historical-checks) records actual build/test/install/compatibility
commands and results. Synthetic SDL checks do not prove native interactive/full-
retail, physical input/IME/audio or whole-language acceptance. Linux/Windows/
hosted CI and recurring custom gameplay/save/reload remain separate gates.
