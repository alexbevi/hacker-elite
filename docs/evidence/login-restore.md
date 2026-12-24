# Compatible login restoration

See [Login loading](login-loading.md) for the loading frame and error messages.
The host prepares a destination before replacing Login and keeps a failed
candidate available for explicit retry.

## Native and source evidence

Read-only Ghidra queries used the [Linux x86 reference](../../UPLINK-ARCHITECTURE.md#binary-and-resource-identities)
at saved revision `1792877132011:770c9b27:3` with no unsaved changes.
The local executable matched the recorded hash.

| Fresh native read | Proven boundary |
| --- | --- |
| LoginInterface::ProceedClick, 0x080eaf30 | Read Name only, enforce its 255-byte budget, show Loading, retain an owned nextName and schedule Script91 after 1 ms. Start the main playlist when enabled. Code is not compared. |
| ScriptLibrary::Script91, 0x0805ce10 | Invoke no-argument App::LoadGame. |
| App::LoadGame(), 0x0804e450 | Consume, free and clear the pending name once. |
| App::LoadGame(char *), 0x0804de90 | Select native save streams; failed open returns to login, failed Game load rebuilds Game, successful ordinary load restores world/dynamics and disconnects/resets before routing by player flags. |

Proceed captures Name without Code, prepares the decoded destination and
publishes only after successful loading. HEONBD01/HESESS01 and legacy UPLKONBD
are standalone engine formats, not native retail world saves.

No Ghidra mutation or native runtime execution was performed. Native timer/loading
presentation, music, World import and broader platform variants remain unverified.
Synchronous standalone loading follows the source-engine boundary deliberately.

## Content and ownership

[LoginLoading](../../src/ui/login_loading.cpp) checks the decoded identity,
supported schemas and stage before handing a checkpoint to
[Frontend](../../src/app/frontend.cpp) once. The
[feedback view](../content/runtime.md#profile-feedback) has no authority
over acceptance, file access or publication. The
[save contract](../content/sessions.md#saves-and-compatibility) defines which
records the active selection can restore.

For a selected gateway, Frontend prepares and draws the explanation and
rereads the checkpoint before replacing Login. For a connected gateway it
prepares the saved boot or desktop destination before publishing the session.
An absent session can initialize once. A retained candidate allows retry
without regenerating its world. Changing checkpoints discards that candidate.

## Validation boundary

The [restore contract](../../tests/login_restore.cpp) covers selected and
connected checkpoints, a saved desktop, Code independence, cancellation,
modal ownership, failed destination preparation and retry. It checks
diagnostic references and compares saved files on failure. The
[driver](../../tests/login_restore.py) uses temporary profiles and synthetic
assets. POSIX file-size limits exercise a partial first save where supported.
These checks do not establish native raster, timing or audio parity.
