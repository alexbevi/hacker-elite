# Frontend session startup

M9c2b connects checked gateway completion to a prepared session owner and the real
selected boot screen. Failed creation, destination or publication keeps explicit
retry available. Completion remains unfinished until a real desktop can be prepared.

## Native and source evidence

Fresh read-only manager status/instances/doctor, PID 9614's Uplink.rep handles,
exact MCP project/program metadata and Program Information identify
`/Users/alex/Uplink.gpr`, program `/Linux/uplink.bin.x86`, x86:LE:32:default,
gcc, base 0x08048000, analyzed and 6710 functions. Imported/on-disk SHA-256 is
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Revision `1792877132011:770c9b27:3` is saved without unsaved changes. Doctor retains
the known basename/exact-path mismatch; exact MCP calls succeed. No Ghidra mutation
or native runtime execution was performed.

| Fresh native function | Boundary |
| --- | --- |
| ScriptLibrary::Script36, 0x08060500 | Remove connection controls, disconnect/reset, enter page 5 and schedule boot after 100 ms. |
| ScriptLibrary::Script42, 0x0805fd80 | Remove check rows, ensure local interface, clear game_firsttime and enter page 6. It does not define the standalone session codec/save-error UI. |
| App::LoadGame, 0x0804de90 | Successful ordinary load restores world dynamics and disconnects/resets before routing. Native world/save import remains unsupported. |

The [three-path source comparison](../source-revisions/2026-11-03-session-startup.json)
records clean HEAD 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. GameSession::open
loads before considering creation, saves a new model before installation and then
applies disconnected/home-route state. MenuController's connected request opens the
session before enterSession; bootComplete chooses boot or desktop. GatewayBoot sets
bootComplete, saves, rolls back on failure and only then requests desktop. Those
are source-engine persistence choices, distinct from native stream transport.

This integration reuses the previously migrated standalone storage/preparation and
boot owners. No extra ScummVM backend or implementation is copied. Existing notices
remain; the source files are read-only references.

## Ownership and order

[CatalogLoginData](../../src/app/catalog_login_options.h) constructs optional
SessionStorage from the same explicit --profiles path as onboarding. It binds that
absolute path, creates no root and never chooses a HOME/default directory.
[Frontend](../../src/app/frontend.h) owns a fixed-address GameSession, optional
SessionOpening and the transient boot/view owners. Shared resources, selected
content and fonts outlive them; screens are destroyed before the session.

After checked checkpoint publication, the accepted connection freezes its VM,
timers and caption/movement. It keeps its scene and Return until:

1. Preparation loads compatible saved state, or only on absence loads the saved
   variant's mask, acquires randomness and runs selected creation/date/delivery.
2. Frontend retains that complete preparation, constructs the selected boot/view
   and draws the initial frame into the unpresented buffer to prepare its textures.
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
records remain available. The frontend consumes one boot intent but keeps rows,
generation and bootComplete=false while reporting the unsupported desktop boundary.
A saved bootComplete record stays unchanged and unpublished until its destination
exists. This slice therefore does not complete M8/M9 or M7c3 restoration routing.

## Content mapping and checks

Boot remains `org.hackerelite.base:session.boot` through gateway-boot-v1, using the
same selected hosts for base/custom providers. Existing creation providers remain
unchanged. Lifecycle/persistence guards stay in C++; no second boot rule or new Lua
capability is introduced. Authored feedback uses session.open.* and session.boot.*
base/en-xa catalogs with [provenance](../../packs/org.hackerelite.base/provenance/session-startup.json).
Base 0.21.0/runtime v21, API 1, Lua/numeric patches, both wire versions and pinned
toolchains/dependencies remain fixed. Catalog-only additions keep gameplay identity.

Synthetic frontend journeys check first-save-before-boot, one initial delivery,
missing-mask/no-storage retry, a real POSIX partial first write with retained
candidate retry after mask removal, failed selected boot preparation/abandonment,
read-only restore with missing mask, preserved booted-state rejection, UTF-8 agents,
custom French boot, one-time pending feedback and Return ownership. Existing
connection checks now expect retained startup retry after checkpoint completion.
The boot contract independently checks rebasing across publication.

Exact local build/install/test results and platform limits are in
[PROGRESS.md](../../PROGRESS.md). CI runs the built harness against installed
base/ICU; the harness is not installed as a product. Windows excludes POSIX resource-
limit injection. This does not establish native raster/audio/gameplay parity.
Clock advancement, autosave/logoff, desktop completion and audio remain separate.
