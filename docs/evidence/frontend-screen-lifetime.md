# Frontend screen lifetime

M8a1 gives live login one concrete owner before adding New User screen replacement.
It reuses the existing adapters and preserves selected behavior. It does not
implement the loading screen, flags, timers, diagrams, dialler or audio.

## Native and source evidence

Read-only queries verified project `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, language `x86:LE:32:default`, gcc, base `0x08048000`,
6,710 analyzed functions and imported SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Revision `1792877132011:770c9b27:3` is saved without unsaved changes. Manager
status/instances responded; doctor retains its known basename/path mismatch.
Exact-path metadata, program options and decompilation verified identity/control
flow without mutation.

| Native anchor | Address | Observed contract |
| --- | --- | --- |
| `MainMenu::RunScreen` | `0x080ec430` | Removes/deletes the prior screen, clears the pointer, closes Game, constructs the selected screen and calls Create. |
| `MainMenu::Remove` | `0x080ec2b0` | Removes/deletes a visible owned screen and clears its pointer. |
| `LoginInterface::NewGameClick` | `0x080ec110` | Clears tooltip with one space, sets first-time option, runs screen 3, schedules script 30 after 2000 ms and conditionally requests main music. |
| `FirstTimeLoadingInterface::Create` | `0x080e90f0` | Guards visibility; registers blank callback-free status text at width-370, height-30, size 370x20; conditionally requests music. |
| `FirstTimeLoadingInterface::Remove` | `0x080e90c0` | Removes its visible status control. |
| `ScriptLibrary::Script30` | `0x0805cc30` | Reveals the public-server connection caption over 1500 ms and schedules script 31 after 1500 ms. |
| `GciTimerFunc` / `GciMainLoop` | `0x08176570` / `0x08176200` | Store SDL tick+delay; dispatch at deadline strictly below current ticks, after events and before idle work. |
| `textbutton_draw` | `0x080554b0` | Scissors to the control, clears its background, draws text and conditionally draws hover/pressed borders. |

Those loading observations constrain M8a2; none of those timers or strings is
implemented in M8a1. The source Interface destructor closes its message box and
removes registered controls. MainMenu owns its active Interface, while source
first-loading owns its phase clock and dialler. That lifetime boundary informs
the new concrete owner without importing the source interface hierarchy, global
native callback registry or Common services. The
[source record](../source-revisions/2026-11-03-screen-lifetime.json) captures
inspected files and their original/current hashes.

## Standalone ownership

[LoginScreen](../../src/app/login_screen.h) contains help, controls, input,
selected Exit/navigation/load/roster/retirement instances and renderer caches.
Callbacks and caches are destroyed before their borrowed input/control/help
state. Input teardown stops its SDL text session and marks retained field work
cancelled. Message boxes remove their controls. An accepted but unanswered
retirement confirmation cannot retire files after its screen is destroyed.

[CatalogLoginData](../../src/app/catalog_login_options.h) retains shared
ICU/content/assets/storage and the static preview scene. It no longer owns live
help or controls. A replacement screen shares those services, gets new VMs and
empty fields/dialogs/tooltip state, and scans profiles afresh. ICU copies retain
its one runtime owner; constructing a second independent runtime is unsupported.
The existing original/private values and on-disk profile bytes remain untouched.

Draw order remains background/login, roster, fields and dialogs. Updates remain
help, fields, dialogs and tooltips, using one caller-provided millisecond tick.
The whole-second cursor clock stays separate. Event/request handling, Exit
dispatch termination and temporary destination feedback remain in the app loop.
No new state machine or policy fallback is introduced.

The frontend CMake target holds app startup composition and the concrete screen.
It links existing login mechanisms; the app and lifetime test use that same
implementation. No generic screen hierarchy is added. A constructor can prepare
a replacement without publishing it; failure unwinds its own input/controls/VMs
while an existing screen remains usable. Actual New User/Return handoff is M8a2.

## Pack boundary and validation

Existing game-owned instances still come from ContentSet::activate. Their rules,
catalogs, host operations and saved-schema contracts are unchanged. Screen-local
VM state starts fresh on recreation; content selection stays frozen. Base remains
`0.7.0`, runtime v7, with no dependency/toolchain change or imported source code.

The new contract constructs the same app owner with independent synthetic
resources, explicit disposable active/retired storage and shared ICU/content.
It destroys a screen with active SDL input, field animation, help, tooltip,
pending navigation and retirement confirmation. Retained field work is cancelled;
dialog controls expire and profile bytes remain unchanged. It then recreates on
the same window, checks fresh state/roster and safe old-row identity handling,
rejects a selected-provider constructor without damaging the current screen,
and repeats successful construction/drawing/teardown.

[historical slice log](../STATUS.md#historical-checks) records regression, installed/native and platform
results. This is a lifetime/ownership check, not a working New User destination,
timer parity, full onboarding implementation, native interactive comparison,
audible result or save-restoration acceptance.
