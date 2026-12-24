# Login retirement

## Native evidence

Read-only queries verified `/Users/alex/Uplink.gpr`, `/Linux/uplink.bin.x86`,
`x86:LE:32:default`, gcc, base `0x08048000`, 6,710 analyzed functions and imported
SHA-256 `ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
The functions retain saved revision `1792877132011:770c9b27:3`, with no unsaved
changes.

| Anchor | Address | Reverified contract |
| --- | --- | --- |
| `LoginInterface::RetireAgentClick` | `0x080eb300` | Bounded Name copy, exact membership in a fresh listing, confirmation or rejection and native catalog wording. |
| `LoginInterface::RetireAgentMsgboxClick` | `0x080ec090` | Closes box first, rereads full current Name, skips empty Name, otherwise attempts retirement then rebuilds rows regardless of result. |
| `App::RetireGame` | `0x0804d2f0` | The optional companion copy precedes the required profile copy. Success of the profile copy gates removal. Standalone storage also checks session copies. |
| `create_yesnomsgbox` / `remove_msgbox` | `0x08052280` / `0x080521d0` | Title and No dismiss the dialog. A supplied Yes callback must close it first. Existing visible boxes reject a new request. |

Keyboard editing and caption reveal continue while the dialog blocks mouse
input to the screen behind it.

## Default rule and ownership

The [login view](../../packs/hacker-elite/src/ui/screens/login.lua) binds the
icon and label to one [profile action](../content/runtime.md#login-screen).
It requests a 255-byte prompt. The host stops at the last complete grapheme
and tests exact membership in a fresh listing. The default view rejects an
empty or unknown name, reports unavailable storage for a match without a
retired directory and otherwise asks for confirmation. The host formats the
name as the literal catalog argument `agent`.

[LoginActions](../../src/ui/login_actions.cpp) closes its own dialog before
reading the full current Name on Yes. Editing and reveal can change this value
while the question is visible. A missing, replaced or empty field stops the
attempt. No and title dismissal leave files and rows alone. An accepted Yes
calls [checked retirement](profile-retirement.md) without another membership
test, then refreshes the roster even if storage failed. Fields and any active
reveal survive. Storage failures report stage and error code without an extra
dialog. A listing error uses fixed error feedback.

## Application and checks

Use `--retired-profiles DIRECTORY` alongside `--profiles`. Neither directory is
created. An explicit selection enables the prompt even if the eventual file
operation will fail.

The [Lua journey](../../tests/lua/scenarios/login.lua) covers prompt wording,
case, byte and grapheme boundaries, replacement bindings, suppression and
rejected confirmations. [SDL and file checks](../../tests/login_retirement.cpp)
cover live edits, stale owners, translated dialogs, opaque profiles, session
slots and refresh after failure. [Application smoke](../../tests/login_retirement.py)
checks configuration without accepting a prompt. These use disposable files
and synthetic input. Physical input and native interactive parity remain open.
