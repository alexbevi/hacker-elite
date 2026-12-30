# Selected login navigation requests

This record covers native Proceed, New User and Options routing.

## Native contract

Read-only Ghidra queries used the [Linux x86 reference](../../UPLINK-ARCHITECTURE.md#binary-and-resource-identities)
at saved revision `1792877132011:770c9b27:3` with no unsaved changes.

| Function | Address | Recovered behavior |
| --- | --- | --- |
| `LoginInterface::Create` | `0x080eb6f0` | New User and Options icon/label pairs share their respective mouse-up callbacks. Proceed has one callback. |
| `LoginInterface::ReturnKeyPressed` | `0x080eb0a0` | Calls ProceedClick with null Button, then reports handled. |
| `LoginInterface::ProceedClick` | `0x080eaf30` | Copies Name before replacing the screen; Code is ignored. No empty-name/credential check. Asserts above 255 bytes, runs screen 2, sets next load name, schedules script 91 after 1 ms, then requests main music when enabled. |
| `LoginInterface::NewGameClick` | `0x080ec110` | Clears tooltip with one space, sets first-time state, runs screen 3, schedules script 30 after 2000 ms, then requests enabled main music. |
| `LoginInterface::OptionsClick` | `0x080eaf00` | Runs screen 4, with no Name/Code read or tooltip update. |

Navigation owns one pending request, replaced on submission and consumed
after dispatch. Only Load carries a username. The standalone request preserves
full UTF-8 Name rather than reproducing a native fixed-buffer assertion.
Invalid UTF-8/NUL fails explicitly; it is never truncated or logged.

## Content mapping

The [login view](../content/runtime.md#login-screen) binds both control pairs
and maps Proceed, Return and keypad Enter to the same submit action.
It requests tooltip dismissal only for New User.
[LoginActions](../../src/ui/login_actions.cpp) checks the command, captures Name
for restore and owns the pending request until frontend dispatch.
Cancellation invalidates retained callbacks.

See [Options](audio-settings.md#options-screen) and
[startup routing](startup-routing.md) for their separate policies.

## Checks and limits

The [Lua journey](../../tests/lua/scenarios/login.lua) checks routing, tooltip
effects and rejected replacement commands. [Host checks](../../tests/login_actions.cpp)
cover Name validation, callback lifetime and SDL event delivery.
Queued SDL input does not establish physical input or native interactive parity.
