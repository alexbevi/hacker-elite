# Selected-provider login Exit

L1b1 retires this historical API and reminder example. [C++ login Exit](cpp-login-exit.md)
records current ownership, close/cancellation behavior and compatibility.

M6c2a binds Exit through the content-pack path and stops the application after a
successful close request. Proceed, New User, Options and retirement remain later
action/profile/onboarding slices. This is a login-only shutdown contract.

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
Those destinations need later profile/onboarding work; they are not implemented
as successful no-ops here.

[The source record](../source-revisions/2026-11-03-login-exit.json) compares login,
request and engine-loop inputs with the initial inventory. Source login routes
Exit through an owned request, consumed immediately after control dispatch.
Later source controller save-before-exit behavior remains for session/desktop
stages. No Common or generic future request layer is imported.

## Pack and host contract

Base `0.3.0` adds `org.hackerelite.base:login.exit`, with one public export
`activate() -> nil`, state schema null, script API 1 and required feature
`login-exit-v1`. The default Lua rule in the former `scripts/login_exit.lua`
requests close and explicitly returns nil. [Pack provenance](../../packs/org.hackerelite.base/provenance/login-exit.json)
records that mapping; no native Lua file is copied.

This feature binds only:

| Host operation | Arguments/result | Effect |
| --- | --- | --- |
| `request_close` | No arguments, nil result | Stages application close. |
| `show_message` | Qualified title ID and body ID, nil result | Stages the existing Close box using scoped plain catalog entries. |

Each activation may stage at most one effect. A successful nil return publishes
it; no request suppresses Exit. Lookup, result-type, budget, cancellation and
script failures discard staged work. Module-time host calls remain forbidden.
A message uses the selected provider's own namespace or a direct dependency;
enabling an unrelated pack grants no access. Runtime errors cancel the action
context and request fixed, localized engine feedback without closing login.
An existing box is preserved. No default-provider rule runs. Required startup
contracts still fail explicitly before binding a broken provider.

`show_message` is a custom extension, not a recovered Exit confirmation. The
installed reminder example, retired in L1b1,
shows its own English/French text on the first click and requests close on a
later click after dismissal. Its Lua upvalue is transient window state.

The typed ABI requires exactly one result, even for nil. Use `return nil` rather
than falling off the function, which returns zero values in Lua. See the official
[Lua function results](https://www.lua.org/manual/5.5/manual.html#3.4.11).
The first focused run caught that distinction in the new rules/fixtures; it did
not require relaxing the existing ABI.

The added host surface advances `scriptRuntimeContract` to
`org.hackerelite.lua-5.5.1.v3`. Lua release/numeric patches are unchanged. Base
version, declarations, script bytes, requirements and the runtime tag change
gameplay fingerprints. The existing help example/fixtures now depend on base
`0.3.0`; exact `0.2.0` dependencies must be updated. Old readers reject the new
required feature. No persistent state schema is introduced; M9 still owns saves.

## Ownership and event loop

[LoginExit](../../src/ui/login_exit.h) activates the selected behavior before
binding either control. Its shared state owns the VM and stages requests;
control/host callbacks hold weak references. Cancellation/destruction makes
retained control callbacks inert without removing a newer owner's bindings.
Content selection, controls and MessageBox outlive the adapter. No field values
are passed to this behavior. Failed construction leaves existing callbacks intact.
Runtime failure disables further activations and requests
`org.hackerelite.base:ui.action.failed.title`/`.body`; these are authored standalone
strings, not native wording. Technical diagnostics are logged once and never
interpolated into that dialog. Dismissal leaves login usable; OS/window close
remains available. Cancellation discards work without an error dialog.

Host calls do not close the window or invoke a response inside the VM. The
application observes the committed close flag after dispatch, stops before
polling/dispatching another queued event, cancels pending help and unwinds through
RAII. Repeated activation after a close request is an error, matching the native
closed-state guard. Window close and OS quit remain independent lifecycle routes.

Live smoke mode queues two Exit releases after help completes. Default Exit
must stop before the second. If a custom rule keeps the app open, smoke mode
waits for any message reveal/presentation, then queues ordinary window close.
An action failure makes smoke return status 1 after that lifecycle, while an
interactive window remains open for dismissal and ordinary quit.
Static previews and the asset-free shell keep the original window-close smoke.

## Checks and limits

[Owner checks](../../tests/login_exit.cpp) cover icon/label routing, selected
suppression, construction rollback, staging failures, duplicate requests, budgets,
catalog scope, cancellation, stale/dead callbacks and retained custom Lua state.
Custom and engine-failure messages reach an SDL window through existing measured
rendering; the failure box dismisses back to the original frame.
[Application checks](../../tests/login_exit.py) cover early dispatch stop, custom
message lifecycle, suppression without default fallback, failure after a request
and missing capability. Synthetic fixtures contain no retail assets.

Executed presets, installed checks and limitations are in [PROGRESS.md](../../PROGRESS.md).
Window/queued-event tests do not prove OS input injection, native interactive
parity or other-platform execution. No gameplay save, audio shutdown or remaining
login action has migrated in this slice.
