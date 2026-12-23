# Frontend session startup

Gateway completion prepares a session and the boot view before publication. Failures
keep explicit retry available. See [Desktop startup](desktop.md) for the final save and
handoff.

## Native and source evidence

Read-only Ghidra queries used the [Linux x86 reference](../../UPLINK-ARCHITECTURE.md#binary-and-resource-identities)
at saved revision `1792877132011:770c9b27:3` with no unsaved changes.
The local executable matched the recorded hash.

| Fresh native function | Boundary |
| --- | --- |
| ScriptLibrary::Script36, 0x08060500 | Remove connection controls, disconnect/reset, enter page 5 and schedule boot after 100 ms. |
| ScriptLibrary::Script42, 0x0805fd80 | Remove check rows, ensure local interface, clear game_firsttime and enter page 6. It does not define the standalone session codec/save-error UI. |
| App::LoadGame, 0x0804de90 | Successful ordinary load restores world dynamics and disconnects/resets before routing. Native world/save import remains unsupported. |

This integration reuses the previously migrated standalone storage/preparation and
boot owners, retaining their copyright/license notices.

## Ownership and order

[CatalogLoginData](../../src/app/catalog_login_options.h) constructs optional
SessionStorage from the same explicit --profiles path as onboarding. It binds that
absolute path, creates no root and never chooses a HOME/default directory.
[Frontend](../../src/app/frontend.h) owns a fixed-address GameSession, optional
SessionOpening and the transient boot/view owners. Shared resources, selected
content and fonts outlive them; screens are destroyed before the session.

After checkpoint publication, the accepted connection stops timers,
caption reveal and movement. It keeps its scene and Return through these steps.

1. Preparation loads compatible saved state, or only on absence loads the saved
   variant's mask, acquires randomness and runs selected creation/date/delivery.
2. Frontend retains the preparation and constructs the selected boot view or,
   for completed saves, the desktop. It draws into the unpresented buffer to
   prepare textures.
3. GameSession rechecks restored state or saves the retained new model. Failure
   preserves preparation/live ownership and the preceding connection.
4. Success transfers prebuilt owners without allocation or Lua calls. UI timers and
   resize starts rebase after elapsed preparation/write work, preserving the initial
   delay. Only the real frontend draw/present publishes the prepared frame.

Failure keeps Retry/Enter and Return. Once the checkpoint is connected, retry
skips its write and does not rerun acknowledgement. A complete candidate is reused
across destination/publication failures; restore never runs mask/seed/initialization
work. No per-frame retry or default-provider fallback occurs. Errors distinguish
resource/content/boot preparation, unsupported saved provider state,
incompatible/changed records, absent storage,
write/cleanup failure and a booted record whose desktop is unavailable. Diagnostics
do not print credentials or entered text. Cleanup after successful publication is
reported without treating the saved model as failed.

Return prepares login first, then releases pending/active state and boot/connection
owners; failed login preparation retains them. Destruction writes nothing. Saved
records remain available. On boot completion, Frontend prepares Desktop from
a completed copy and saves before switching screens. Failure retains the rows
and offers a retry without running boot again.

## Content mapping and checks

The [boot view](gateway-boot.md) uses the selected
[sequence bindings](../content/runtime.md#connection-sequences). Frontend
owns persistence and uses the `session.open.*` and `session.boot.*` messages.
[Startup checks](../../tests/session_startup.cpp) cover candidate preparation,
first save, failure recovery and Return. [Gateway sound checks](../../tests/gateway_sounds.cpp)
cover completion retry and the direct desktop path for completed saves.
