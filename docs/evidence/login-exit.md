# Selected-provider login Exit

The native Exit icon and label close Login immediately. The selected
[login view](../content/runtime.md#login-screen) binds both controls.

## Native evidence

Read-only MCP verified project Uplink at `/Users/alex/Uplink.gpr`, program
`/Linux/uplink.bin.x86`, `x86:LE:32:default`, gcc, base `0x08048000`, 6,710 analyzed
functions. The saved revision remains `1792877132011:770c9b27:3`, without unsaved
changes. The imported/pinned executable SHA-256 is
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Manager status/instances responded; doctor retains its basename/path mismatch.
Exact program-path MCP queries succeeded.

`LoginInterface::Create` at `0x080eb6f0` binds both `exitgame` and `exitgame_text`
mouse-up callbacks to `ExitGameClick` at `0x080eaee0`. That function calls
`App::Close` at `0x0804d5b0`, with no field read, credential check, confirmation or
timer. Close asserts that the app is not already closed, sets closed before
teardown, then resets ECL and releases game/options/fonts/resources/audio owners.

The neighboring callbacks were checked to establish dependency boundaries:
`OptionsClick` at `0x080eaf00` runs screen 4; `ProceedClick` at `0x080eaf30` copies
Name, runs loading screen 2 and schedules script 91; `NewGameClick` at `0x080ec110`
clears the tooltip, sets first-time state, runs screen 3 and schedules script 30.
See [Login navigation](login-navigation.md) for those destinations.

<a id="pack-and-host-contract"></a>

## Exit controls

The base view sends `host.command("exit", "")` without reading any fields.
[LoginActions](../../src/ui/login_actions.cpp) guards the pending request
against duplicate activation. Cancellation drops it and disables callbacks.

## Ownership and event loop

[Frontend](../../src/app/frontend.cpp) consumes the request after input
dispatch through the same [checked close](session-exit.md) as F12 and SDL
quit. Once accepted, the loop stops before polling another event. Views can
redirect or suppress their own controls. They cannot intercept window close.

## Checks and limits

The [Lua journey](../../tests/lua/scenarios/login.lua) exercises both controls,
a suppressed icon, a redirected label and a replacement Exit button.
[Host checks](../../tests/login_actions.cpp) cover duplicate activation,
cancellation and failed binding. [Application checks](../../tests/login_exit.py)
cover shutdown with and without the default controls. Queued events do not
establish physical input or native runtime parity.
