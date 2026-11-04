# Selected autosave

M9e1 connects real-time autosave to checked in-session storage, including paused
and unfinished-boot sessions. Manual and exit-triggered saving remain M9e2.

## Native and source evidence

Fresh read-only queries identify project /Users/alex/Uplink.gpr, exact program
/Linux/uplink.bin.x86, x86:LE:32:default, gcc, base 0x08048000 and 6,710 analyzed
functions. Imported and freshly hashed on-disk SHA-256:
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Reads use saved revision 1792877132011:770c9b27:3, unsaved false. Manager status,
instances, exact metadata, Program Information and PID 9614 project handles verify
selection. Doctor retains the known basename/program mismatch. No Ghidra mutation
or native runtime execution was performed.

| Native anchor | Proven contract |
| --- | --- |
| Game::Update, 0x0805ab80 | World/View/Interface run only at positive speed. Autosave is outside that gate. time() must be strictly greater than last+60; save once and read time() again after the attempt. |
| App::SaveGame, 0x0804d880 | Skip NEWAGENT. Open temporary output, serialize, close/encrypt and copy to the profile. Open/copy failures return; Game::Update still advances its boundary. This unchecked native world format is excluded. |

The [three-path source comparison](../source-revisions/2026-11-04-session-autosave.json)
records clean HEAD 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. Source open initializes
_lastAutosave from current monotonic milliseconds/1000. autosaveDue requires an
active state and a whole-second difference >60, without a speed/bootComplete gate.
autosave advances its boundary after both success and failure, including measured
write time. The controller captures supported desktop state, writes through checked
storage and reports errors. The engine calls it after menu/buttons/Desktop updates.
Existing standalone services are reused; no Common or save backend is copied.

## Standalone ownership and policy

[SessionAutosave](../../src/game/session_autosave.h) prepares one selected VM in
SessionOpening alongside the clock. Publication transfers it without executing Lua;
Frontend starts its scalar timer after publication. Unpublished preparations never
run it. Restore starts fresh transient timer/locals without initialization/delivery.
Default selected session.autosave exports due(integer)->boolean, owns elapsed >60
and has no hosts. The same API allows custom intervals or suppression. Invalid
feature/export/module declarations reject preparation; wrong results, cancellation,
errors or exhausted budgets disable the selected rule once without default fallback.

C++ computes elapsed floor-second differences, retaining the last-attempt fraction
through uint32 tick wrap. Timestamps before a rebased start/attempt are ignored;
observations must occur within half a uint32 tick cycle. These monotonic-clock
conventions follow the source's timing role rather than native wall-clock jumps.
The rule can run every frontend update; Lua call count is not elapsed time.

Frontend services autosave after UI. Each due result attempts one checked save,
then records the completion time, including failed I/O. A late update never catches
up multiple intervals. Storage failure preserves selected bytes/live fields and
permits a later interval to retry. Success advances only generation, preserving
active route/connection, supported world fields and the publication revision.
Live views remain bound. Reset, replacement or successful logoff retires the timer
and its queued notice. No extra write happens on these transitions in this slice.

Boot completion can wait across autosave. Its captured revision and encoded semantic
state must still match, but generation is transport state that local saves may
advance. Completion normalizes only generation for freshness comparison and rebases
its candidate before checked save. Other changes and stale external storage still
reject. Prepared Desktop resources and the world are retained across retry.

Frontend::waitTimeout keeps the existing 16ms animation wake. An otherwise idle
session with a running autosave wakes at the next whole-second boundary. Paused
sessions therefore save while reporting no UI motion; failed providers remove
these idle wakes. The application still uses SDL_WaitEventTimeout and reports SDL
wait errors through its existing lifecycle path.

The authored session.autosave.failed and session.autosave.stopped messages distinguish
write failure from a stopped rule. They wait for unrelated modals rather than
replacing confirmation/pause/retry boxes. A later successful save clears an obsolete
queued write error. Neither error dumps arbitrary script text
or credentials. See the [pack contract](../CONTENT_PACKS.md#implemented-m9e1-session-autosave)
and [provenance](../../packs/org.hackerelite.base/provenance/session-autosave.json).
Base 0.30.0/runtime v30 reject preceding v29 gameplay records unchanged; catalog-only
changes remain compatible. API 1, wire versions and all pins stay fixed.

## Checks and limits

Synthetic checks cover strict 60/61-second boundaries with nonzero millisecond
phase, I/O-inclusive rebasing, tick wrap, cancellation and pre-publication inactivity.
Frontend checks cover paused/boot autosave, second-boundary wake selection, complete
encoded state preservation, generation-only publication, no catch-up, restart,
nonregular-slot and POSIX partial-write failure, deferred retry and unrelated-modal
ownership. Direct owner checks preserve live revision and pending completion across
local saves, then retire autosave on reset. Custom rules cover a shorter interval,
suppression, retained locals, wrong results, errors, budget exhaustion, missing
feature and illegal module calls. UI-only test timestamps stay below autosave's
interval so their existing read-only assertions still isolate UI behavior.

Exact build/install/backend results are recorded in [PROGRESS.md](../../PROGRESS.md).
CI configuration is separate from execution. Tests use authored resources and
temporary profiles. Native world saves, provider-state transport, manual/exit saves,
audio, platform variants and native raster/timing/gameplay parity remain outside
this result. Original source, retail inputs and personal profiles stay unchanged.
