# C++ login navigation

L1b2 retires the three navigation behaviors and login-navigation-v1. The existing
[LoginActions](../../src/ui/login_actions.cpp) now takes CatalogSet, prepares UI
feedback and binds C++ requests. Loading, onboarding/music and game initialization
retain their own consumers. Options stays explicitly unavailable.

## Native and source evidence

Fresh read-only MCP calls verify project Uplink and exact `/Linux/uplink.bin.x86`,
x86:LE:32:default/gcc, base 0x08048000, 6710 functions and 33 memory blocks.
Program Information reports analyzed=true and executable SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`, matching
the disk binary. PID 9614 holds `/Users/alex/Uplink.rep` database files. Manager
status/instances identify the live project; doctor retains the known basename/
qualified-program mismatch. Exact-path MCP reads succeed.

| Re-read anchor | Contract used here |
| --- | --- |
| LoginInterface::Create 0x080eb6f0 | New User and Options icon/label pairs share their callbacks; Proceed binds its callback. |
| LoginInterface::ReturnKeyPressed 0x080eb0a0 | Calls ProceedClick with null Button and reports handled. |
| LoginInterface::ProceedClick 0x080eaf30 | Copies Name before screen replacement; ignores Code and accepts empty Name. Runs screen 2, schedules script 91 after 1 ms and requests enabled main music. |
| LoginInterface::NewGameClick 0x080ec110 | Clears tooltip with one space, sets first-time, runs screen 3, schedules script 30 after 2000 ms and requests enabled main music. |
| LoginInterface::OptionsClick 0x080eaf00 | Runs screen 4 without Name/Code reads or tooltip update. |

Reads retain saved revision 1792877132011:770c9b27:3, unsaved=false. No annotation,
repair or native execution is performed. [The source comparison](../source-revisions/2026-11-06-cpp-login-navigation.json)
confirms unchanged login/menu inputs since the earlier recovery. The original
inventory, source HEAD/status and all 153 captured source hashes remain intact.
No ScummVM code is imported. [Earlier evidence](login-navigation.md) records the
retired API and destination-adoption history.

## Ownership and compatibility

C++ owns an optional LoginRequest with an owned Name snapshot. Taking clears it;
new requests replace it; cancellation clears pending work/errors and disables
retained weak callbacks. A stale owner cannot remove replacement bindings.
Required UI text is prepared before callback publication. Text/namespace failure
leaves the prior owner's bindings usable.

Proceed validates full UTF-8 Name through the existing TextBuffer adapter,
including NUL rejection and its 1-MiB bound. This preserves the existing Unicode
extension instead of the native above-255-byte assertion. Code is neither read
nor authenticated here. Invalid Name preserves an earlier request, disables only
Proceed and shows fixed localized action-failure text. A one-shot error records
destination/detail; Frontend logs no detail or entered value. Options and New
User keep working. New User clears tooltip before publishing its request.
Return uses the same Proceed binding under an open message box.

The three VMs and request_load/request_new_user/request_options/show_message
hosts are removed. So are their module/suppression/Name-rewrite/message fixtures.
The initial-loading harness removes only its two retired New User interception
fixtures; default entry/timing and loading-provider failure rollback remain.
No hidden rule or default-provider fallback is introduced.

Base-qualified labels and ui.action feedback IDs remain in catalogs, independent
of retired behavior authority. Normal translation contributions preserve gameplay
identity. Base 0.61.0/runtime org.hackerelite.lua-5.5.1.v61 version the removal and
38 remaining behaviors/modules. Old capability requirements and replacements of
all three missing targets reject explicitly. v60 checkpoints/sessions reject
unchanged; no converter or saved schema/wire change is introduced.

## Checks and limits

[The navigation contract](../../tests/login_actions.cpp) checks full/empty/Unicode
Name snapshots, ignored invalid Code, pending replacement/consumption, icon/label
routing, tooltip behavior, cancellation, stale/dead bindings, constructor text
failure and invalid UTF-8/NUL feedback. Queued SDL mouse/Return events exercise
Options and Name under an open message box. Default English/pseudo unavailable
feedback reaches the renderer. Legacy feature/target packs reject before use.

Field-caption checks retain live edited-prefix Proceed. Login-loading checks
retain record decoding/feedback. Initial-loading checks retain default New User
entry and failed destination preparation keeping the old login/input. Session
and provider/catalog regressions cover their unchanged mechanisms.
[historical slice log](../STATUS.md#historical-checks) records exact commands/results, fresh installed
inputs, compatibility rejection and actual platform scope.

Synthetic fixtures contain no retail assets. Cocoa/Metal harness checks are
separate from physical input, native interactive/full-retail parity and other-
platform execution. Game initialization/clock rules are unchanged; this UI move
does not establish recurring custom-gameplay/save/reload acceptance.
