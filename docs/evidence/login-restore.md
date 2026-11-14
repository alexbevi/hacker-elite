# Compatible login restoration

L1b5 retires this historical feedback/restore UI API. [C++ load ownership](cpp-login-loading.md)
records the current controller, catalogs and compatibility.


M7c3a connects Proceed to the existing explanation and session/boot destinations.
The acceptance boundary is prepare-before-publication with retained explicit retry,
not native world-save import or completed desktop gameplay.

## Native and source evidence

Read-only manager status/instances/doctor and exact MCP queries identified
`/Users/alex/Uplink.gpr`, `/Linux/uplink.bin.x86`, x86:LE:32:default, gcc,
base 0x08048000, 6,710 analyzed functions, imported/on-disk SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Saved revision `1792877132011:770c9b27:3` has no unsaved changes. PID 9614 holds
the Uplink.rep project; doctor still reports the known basename/exact-path mismatch.
Exact project/program metadata and Program Information verify the responding binary.

| Fresh native read | Proven boundary |
| --- | --- |
| LoginInterface::ProceedClick, 0x080eaf30 | Read Name only, enforce its 255-byte budget, show Loading, retain an owned nextName and schedule Script91 after 1 ms. Start the main playlist when enabled. Code is not compared. |
| ScriptLibrary::Script91, 0x0805ce10 | Invoke no-argument App::LoadGame. |
| App::LoadGame(), 0x0804e450 | Consume, free and clear the pending name once. |
| App::LoadGame(char *), 0x0804de90 | Select native save streams; failed open returns to login, failed Game load rebuilds Game, successful ordinary load restores world/dynamics and disconnects/resets before routing by player flags. |

The [two-path source comparison](../source-revisions/2026-11-03-login-restore.json)
records clean HEAD 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. LoginInterface::proceed
snapshots Name without Code. MenuController::handleRequest reads temporary owned
onboarding state, prepares the selected explanation or opens the connected session,
then promotes profile/request/screen state. The source engine uses UPLKONBD and its
own session formats; neither those formats nor HEONBD01/HESESS01 are native world
saves. This slice reuses standalone owners without copying another ScummVM backend.

No Ghidra mutation or native runtime execution was performed. Native timer/loading
presentation, music, World import and broader platform variants remain unverified.
Synchronous standalone loading follows the source-engine boundary deliberately.

## Content and ownership

[LoginLoading](../../src/ui/login_loading.cpp) activates the selected
`org.hackerelite.base:login.load-feedback` instance. Providers opt into
`login-restore-v1` in addition to the existing feedback feature. C++ reads fresh
records and checks canonical gameplay, digest and required schemas; only an eligible
candidate enables request_restore. Lua chooses one message, one restore or no effect.
An explicit successful nil publishes the staged effect. Wrong result, module-time
call, duplicate/mixed effects, script failure and cancellation publish nothing.
An unrelated modal also prevents restoration. No default provider runs after custom
failure or suppression. Providers lacking the opt-in retain decode-only feedback.

The former `scripts/login_load_feedback.lua` rule
requests restore on ready and maps other outcomes to catalogs. New legacy-import,
gameplay-mismatch, state-unavailable and destination-failed bodies are authored
feedback, not native text. The [pack guide](../CONTENT_PACKS.md#implemented-m7c3a-login-restoration)
defines status/stage semantics and custom authoring. Credentials remain in C++.

[Frontend](../../src/app/frontend.cpp) retains a pending profile separately from its
active onboarding state. Selected checkpoints prepare explanation, view and initial
textures before rereading the checkpoint and replacing login. Connected checkpoints
use SessionOpening: existing state needs no mask, seed or initialization; genuinely
absent slots create once and save before boot. A complete candidate survives failed
destination/publication retries. A different checkpoint invalidates pending work.
New User/Return prepare their destination before releasing pending/active owners.

Failures keep login, fields and saved bytes. The load consumer owns its error dialog,
so Proceed can retry after correcting resources or storage without replaying rules.
Success transfers prepared owners only after checked publication. Booted sessions
remain preserved and rejected until a real desktop exists. Required persistent Lua
state and legacy conversion remain unsupported, never silently regenerated.

Base 0.22.0/runtime v22 record the new host and default rule. Earlier v21 gameplay
records fail compatibility unchanged; no converter or identity stamping is provided.
API 1, wire versions, Lua/numeric patches and toolchain/dependency pins stay fixed.
Catalog-only changes still do not affect gameplay identity. Installed selection SHA-256
is `78f4a453899b4108007f429b6a13addd23b5509279fb8df1f3fc90e241b4cc10`.

## Validation boundary

The synthetic login-restore contract exercises selected resume/continuation,
connected restart with absent mask, saved RNG/state/password preservation despite
an unrelated entered Code, UTF-8 Élodie and pseudo-locale rendering. It checks
missing explanation assets, bad boot preparation, explicit retry, New User
abandonment, booted-state preservation, one-shot intent/cancellation and modal
ownership. POSIX file-size limits force a partial first save; retry with an absent
mask proves candidate retention. Windows excludes that resource-limit injection.

Custom French messages, deferred and silent providers, invalid result/effect/scope,
missing feature and forced legacy/mismatch/state requests test the extension point
separately from default behavior. Every read-only path compares file bytes and
modification times. Initial test fixture errors used an invalid age and overlapping
ICU owners; both were corrected before the passing checks.

Installed-content journeys passed from /tmp through dummy/software and Cocoa/Metal;
the harness remains a build artifact and consumes installed base/ICU. The installed
asset-free app lifecycle passed. A v21 session created by the preceding installation
fails v22 compatibility before missing-mask/invalid-seed work and preserves bytes
and timestamps. Base/example bytes and all three installed NOTICE copies match.
The configured Linux/GCC, Windows/MSVC and macOS/AppleClang CI now includes this
installed-content contract; remote jobs were not run. Exact suite results and local
toolchain versions are recorded in [historical slice log](../STATUS.md#historical-checks).

These checks establish supported state/ownership and rendered execution, not native
raster, timing, audible, gameplay or whole-language parity. Linux, Windows, arm64
macOS, minimum compilers, desktop, clock/autosave/logoff, provider-state transport
and native world saves remain outside this result. No retail inputs or personal
profiles were used or changed. The original source checkout remains read-only.
