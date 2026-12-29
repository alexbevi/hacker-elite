# Checked save-and-quit

A platform close request first saves a live session when required. A failed save leaves
the session live and requires another explicit close request.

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

Standalone F12/quit handling uses checked save-before-exit. Failure keeps
processing rather than closing. Save preserves connection/route; logoff saves
a disconnected copy. This checked failure boundary is stronger than native
F12's unchecked save.

## Standalone contract

[Frontend](../../src/app/frontend.cpp) handles SDL_QUIT, its own window-close event
and the close binding selected by the [input view](../content/runtime.md#frontend-input-routing).
The default binding is the first F12 key-down. Selected login Exit calls the
same close operation. Only a published session requires a save.

The [selected exit view](../content/runtime.md#session-exit) chooses whether
to capture the Desktop editor draft before saving through GameSession::save.
Success advances the save generation while preserving the connection, route,
semantic revision and unfinished-boot status. Once close is accepted, the frontend
stops dispatch and updates. Owners remain valid until normal application teardown.
The bare asset-free shell still closes directly.

Failure retains the world, screen and selected files. The default
[save feedback view](../content/runtime.md#session-save-feedback) uses
`hacker-elite:session.exit.failed` to explain that quit was canceled. Closing
the dialog leaves the session active until a new explicit quit request.
Cleanup warnings after successful publication leave the save accepted.

The [login view](login-exit.md) can request close through its selected action.
The host handles platform close even when the input view fails.

## Verification and limits

The synthetic session-exit contract covers all three triggers with/without a
session, modal independence, ignored releases/repeats/foreign windows, save-before-
close, retained control ownership, no post-close writes, blocked/partial-write
failure, deferred feedback, explicit retry, unfinished boot, unpublished restore
candidates and preserved connection/route. It also checks a replacement function
key and recovery after a replacement attempts to close on a repeat. It checks
that a replacement can save the session draft without capturing the open editor
and that a rejected exit plan leaves the editor and saved files intact. POSIX partial-write injection uses a
bounded file-size limit; Windows configures the portable blocked-path checks.

Debug, Release and AddressSanitizer each run the focused lifecycle/storage/UI suite.
The built contract also consumes installed base/ICU content from a directory with
spaces and non-ASCII characters, using dummy/software and Cocoa/Metal. Installed
CLI checks restore a preceding v30 record unchanged before missing-mask/invalid-
seed work, verify the gameplay fingerprint and compare installed packs/notices.

These are local Intel macOS checks and injected SDL events, not interactive OS quit
traces, native world-save compatibility, full gameplay or native visual parity.
Linux/GCC and Windows/MSVC CI include the installed contract but were not executed
here. First-time preferences, special end-game saves, full provider-state transport,
world events, audio and remaining desktop destinations are outside this slice.
