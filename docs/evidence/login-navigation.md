# Selected login navigation requests

L1b2 retires this historical UI API. [C++ login navigation](cpp-login-navigation.md)
records the current controller, catalog mapping and compatibility boundary.

M6c2b binds Proceed, New User and Options through selected content providers.
These are request contracts. Profile loading, onboarding and Options screens
remain explicit destination work; the application currently reports them as
unavailable and keeps login open. Retirement remains M7.

## Native contract

Read-only Ghidra queries verified `/Users/alex/Uplink.gpr`, program
`/Linux/uplink.bin.x86`, `x86:LE:32:default`, gcc, base `0x08048000`, 6,710
functions and analyzed state. Imported executable SHA-256 is
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Saved revision `1792877132011:770c9b27:3` had no unsaved changes. Manager
status/instances responded; doctor retains the known basename/path mismatch.
Exact-path MCP queries succeeded. No Ghidra mutation was made.

| Function | Address | Recovered behavior |
| --- | --- | --- |
| `LoginInterface::Create` | `0x080eb6f0` | New User and Options icon/label pairs share their respective mouse-up callbacks. Proceed has one callback. |
| `LoginInterface::ReturnKeyPressed` | `0x080eb0a0` | Calls ProceedClick with null Button, then reports handled. |
| `LoginInterface::ProceedClick` | `0x080eaf30` | Copies Name before replacing the screen; Code is ignored. No empty-name/credential check. Asserts above 255 bytes, runs screen 2, sets next load name, schedules script 91 after 1 ms, then requests main music when enabled. |
| `LoginInterface::NewGameClick` | `0x080ec110` | Clears tooltip with one space, sets first-time state, runs screen 3, schedules script 30 after 2000 ms, then requests enabled main music. |
| `LoginInterface::OptionsClick` | `0x080eaf00` | Runs screen 4, with no Name/Code read or tooltip update. |

[Source review](../source-revisions/2026-11-03-login-navigation.json) compares
login/MainMenu/controller inputs against the initial inventory. ScummVM owns a
single pending request, replaces it on submission and consumes it after dispatch.
Only Load owns a username. Its standalone counterpart preserves full UTF-8 Name
rather than reproducing the native fixed-buffer assertion. Invalid UTF-8/NUL
requests fail explicitly; they are never truncated or logged.

## Content mapping

Base `0.4.0` adds required feature `login-navigation-v1`, script API 1, Lua 5.5
and three behaviors with null state schemas:

| Behavior | Public export | Scoped request host |
| --- | --- | --- |
| `org.hackerelite.base:login.proceed` | `activate(name: string) -> nil` | `request_load(name: string) -> nil` |
| `org.hackerelite.base:login.new-user` | `activate() -> nil` | `request_new_user() -> nil` |
| `org.hackerelite.base:login.options` | `activate() -> nil` | `request_options() -> nil` |

Default Lua rules request their respective destination and explicitly return
nil. Each VM also receives `show_message(title_id, body_id) -> nil`, with the same
plain selected-provider/direct-dependency catalog scope as Exit. Other actions'
request functions, fields and Code are not exposed. A custom Proceed rule may
validate/change Name, suppress loading or show its own catalog message. It cannot
perform profile I/O or implicitly acquire a default provider.

Each activation stages zero or one navigation/message effect. A successful
single nil result publishes it; zero effects suppress the action. Script, scope,
result, budget and cancellation failures discard staged work. A failed context
is disabled independently, shows authored common action-error feedback and
never falls back. Existing boxes are preserved. Cancellation produces no error
box. Module-time requests remain forbidden.

The New User request operation clears the tooltip only when committed. This is
part of the UI transition request mechanism; onboarding state/timers remain in
M8. No first-time flag, timer, world state, profile or playlist is fabricated here.
Only Load retains Name. A newer committed request replaces the pending slot;
`takeRequest` returns an owned value and clears it. Cancellation clears pending
requests. Message-only/suppressed/failed activations leave an earlier accepted
request alone. The application consumes after each input dispatch.

[LoginActions](../../src/ui/login_actions.h) owns independent behavior instances.
Control/host callbacks hold weak owner state. Every selected module initializes
before any binding is published, so failure in the last module leaves the old
bindings intact. Cancel/destruction makes retained callbacks inert; an old owner
never removes newer bindings. Content, controls and message boxes outlive it.
Return still reaches Proceed while a message box is visible.

Missing destinations use authored base catalog entries
`ui.action.unavailable.title`, `ui.action.load-unavailable.body`,
`ui.action.new-user-unavailable.body` and `ui.action.options-unavailable.body`.
They contain no entered values or native wording. This temporary consumer must
be replaced as real destinations migrate. It does not disable the provider.
Runtime failure uses `ui.action.failed.title`/`.body`; automatic logs report only
the selected provider because a script's diagnostic can echo Name. The owned
technical detail is available to an explicit caller through `takeError`, once.

Runtime contract advances to `org.hackerelite.lua-5.5.1.v4`. Lua release/numeric
patches and script API 1 are unchanged. Base declarations/scripts/features and
runtime tag change gameplay fingerprints. Existing examples and test pack pins
now depend on base `0.4.0`; external exact older pins need updating. Catalog-only
changes remain outside gameplay identity. No saved schema is introduced.

## Checks and limits

[Contract checks](../../tests/login_actions.cpp) use original synthetic resources
and custom Lua/catalog packs. They cover default routing and full/empty/Unicode
Name snapshots, ignored Code, pending replacement/consumption, tooltip rollback,
queued SDL mouse/Return routing under a message box, custom Name policy/suppression, scoped messages,
module-time and late-module failures, invalid UTF-8/NUL, bad result, duplicate
requests, budget, cancellation and stale/dead callbacks. A failed provider leaves
other actions active. Installed/native and sanitizer results are recorded in
[historical slice log](../STATUS.md#historical-checks).

Actual SDL windows present custom messages and temporary feedback in English
and the pseudo-locale. These checks do not establish OS input injection, native
interactive parity, other-platform execution, profile I/O, onboarding timings,
Options implementation or music. Future destinations must consume the existing
owned request and preserve their own native ordering before M7/M8 acceptance.
