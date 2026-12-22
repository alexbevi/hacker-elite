# Selected-provider login Exit

The native Exit icon and label close Login immediately. C++ owns the same
action in the standalone application.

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

The [Exit owner](../../src/ui/login_exit.cpp) binds the icon and label to a
close request. The fixed C++ action replaced the former Lua API.

## Ownership and event loop

The application observes the close request after input dispatch. The Exit
owner can cancel pending work and makes retained callbacks inert on retirement.

## Checks and limits

[Owner checks](../../tests/login_exit.cpp) cover icon and label routing.
[Application checks](../../tests/login_exit.py) exercise shutdown through an
SDL window. Queued events do not establish physical input or native parity.
