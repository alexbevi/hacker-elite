# Checked save-and-quit

M9e2 connects platform close requests to existing checked session storage. The
observable result is that a required save succeeds before close is accepted;
failure preserves the live session and requires another explicit request.

## Native and source evidence

Fresh read-only queries verified `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default, gcc, base 0x08048000 and 6,710 analyzed
functions. Imported and freshly hashed on-disk SHA-256:
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Saved revision 1792877132011:770c9b27:3 reports no unsaved changes. Manager status,
instances, exact metadata, Program Information and PID 9614 project handles
establish selection. Doctor reports the known basename/program-path mismatch;
its other checks pass. No Ghidra mutation or native runtime execution was used.

| Native anchor | Observed contract |
| --- | --- |
| specialkeyboard, 0x08050d70 | When App is open, special key 12 checks Game::IsRunning, saves the player if running, then calls App::Close. This is save-and-quit. |
| App::Close, 0x0804d5b0 | Sets closed before closing game/UI, world, resources and platform owners. Native teardown is not imported. |
| App::SaveGame, 0x0804d880 | Skips NEWAGENT; native temporary serialization/encryption/copy has unchecked open/copy failure returns. Standalone uses its existing checked two-slot format. |
| App::Update, 0x0804dad0; Script51, 0x0805e770 | Special dead/end-game/return save paths were inspected but remain excluded: their world states are unimplemented. |

The [four-path source comparison](../source-revisions/2026-11-04-session-exit.json)
records clean HEAD 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. Metaengine explicitly
binds SAVEQUIT to F12. The engine gates quit/launcher return/SAVEQUIT/selected Exit
through prepareExit before ordinary UI dispatch. Failure cancels quit and continues
processing. The controller captures supported desktop state and rejects close
when saving fails. GameSession::save preserves connection/route; logoff separately
saves a disconnected copy. No ScummVM keymapper, compatibility layer or save backend
is copied. The checked failure boundary is stronger than native F12's unchecked save.

## Standalone contract

[Frontend](../../src/app/frontend.cpp) handles SDL_QUIT, its own window-close event
and its own non-repeated F12 key-down before UI dispatch. Key releases, repeats and
foreign-window events do not save or close. Selected login Exit calls the same
requestClose consumer. With no published session it performs no storage operation;
an unpublished prepared candidate is not a live session.

A live session is saved through GameSession::save. Success advances generation
while preserving fields, connection/route, semantic revision and unfinished-boot
status. Close acceptance stops later dispatch/updates; owners remain valid until
normal application teardown. The bare asset-free shell still closes directly.

Failure retains the world, screen and selected files. Engine-owned catalog key
`org.hackerelite.base:session.exit.failed` explains that quit was canceled. It waits
behind an unrelated modal and takes priority over pending autosave feedback. Closing
feedback does not retry or close; only a fresh explicit quit request does. Cleanup
warnings after successful publication do not undo an accepted save.

This is platform lifecycle/storage integrity, not new gameplay policy. Existing
`org.hackerelite.base:login.exit` remains selected Lua for the login button. Global
F12 and OS close have no new host grants and remain available independently of that
provider. Authored English/pseudo-locale feedback belongs to the base catalogs;
there is no native failure caption to copy. No Lua surface, base release, runtime
contract, wire schema or gameplay fingerprint changes: base 0.30.0/runtime v30
records remain compatible. See [pack guidance](../CONTENT_PACKS.md#implemented-m9e2-checked-shutdown).

## Verification and limits

The synthetic session-exit contract covers all three triggers with/without a
session, modal independence, ignored releases/repeats/foreign windows, save-before-
close, retained control ownership, no post-close writes, blocked/partial-write
failure, deferred feedback, explicit retry, unfinished boot, unpublished restore
candidates and preserved connection/route. POSIX partial-write injection uses a
bounded file-size limit; Windows configures the portable blocked-path checks.
Existing login-exit tests retain selected default/custom provider coverage.

Debug, Release and AddressSanitizer each run the focused lifecycle/storage/UI suite.
The built contract also consumes installed base/ICU content from a directory with
spaces and non-ASCII characters, using dummy/software and Cocoa/Metal. Installed
CLI checks restore a preceding v30 record unchanged before missing-mask/invalid-
seed work, verify the gameplay fingerprint and compare installed packs/notices.
Exact results are recorded in [historical slice log](../STATUS.md#historical-checks).

These are local Intel macOS checks and injected SDL events, not interactive OS quit
traces, native world-save compatibility, full gameplay or native visual parity.
Linux/GCC and Windows/MSVC CI include the installed contract but were not executed
here. First-time preferences, special end-game saves, full provider-state transport,
world events, audio and remaining desktop destinations are outside this slice.
