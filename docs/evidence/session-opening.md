# Prepared session ownership

M9c1 separates session preparation from live publication. A caller can inspect a
complete candidate, prepare its destination and retain that same candidate across
save retry. GameSession owns the active model independently of screens. This slice
delivers the ownership API and installed --open probe; frontend boot routing is next.

## Native and source evidence

Read-only manager status/instances/doctor, PID 9614's Uplink.rep handles and exact
metadata/options/function reads identify `/Users/alex/Uplink.gpr`, program
`/Linux/uplink.bin.x86`, x86:LE:32:default, gcc, base 0x08048000, analyzed state
and 6710 functions. Imported/on-disk SHA-256 is
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Saved revision `1792877132011:770c9b27:3` has no unsaved changes. Doctor retains
the known basename/path mismatch; exact queries work. No Ghidra mutation or native
runtime execution was performed.

Fresh App::LoadGame at 0x0804de90 restores the native Game/world and, on its ordinary
successful path, calls Connection::Disconnect at 0x0811fff0 and Reset at 0x08120a40
before routing. Reset clears the active location list, adds the owner's home and
clears connection/trace progress. Disconnect also performs native log/security and
remote-host work. Only disconnected/home-route state exists in the supported source
subset; full log, trace, security and native world side effects are not implemented.
Native time-based libc reseeding remains deliberately separate from portable RNG.

The [seven-path source comparison](../source-revisions/2026-11-03-session-opening.json)
records clean source HEAD 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. GameSession::open
reads existing state first. Only absence loads a mask and creates state, and new
state must save before replacing the active owner. It then clears connected and
sets the route to localhost while preserving savedRoute. MenuController handles
kGatewayConnected and kLoadGame through open before enterSession chooses boot or
the desktop using bootComplete. Source clock/autosave/logoff and GUI services are
not copied. The GPL notice remains in game_session.cpp.

Standalone splits the source's open operation so destination preparation can fail
before persistence/live replacement. It also retains a failed first-save candidate,
rather than rerunning source creation on another open call. These are explicit
ownership/retry decisions, not claims about native save transport or UI parity.

## Ownership and order

[SessionOpening](../../src/game/game_session.h) is a move-only preparation. It owns
the candidate, a value copy of the selected SessionStorage path and, for restore,
a canonical encoded baseline of the saved state. No callback, resource, ContentSet
pointer, SDL object or script instance is retained. The synchronous creation factory
is engine code, not a Lua capability, and must only prepare a new state.

prepareSession checks cancellation and calls checked storage load before considering
creation. Existing state never invokes the factory, reads a mask, acquires a seed or
runs initialization/date/delivery rules. Absent slots invoke the supplied factory
once, forwarding cancellation. Its result must have generation zero, boot incomplete
and the requested agent/gateway/stage. Diagnostic releases do not affect identity.
Other fields undergo full selected-content validation. Required provider state remains explicitly unsupported through storage.

Preparation resets connected to false and the active route to localhost, preserving
boot status, savedRoute, dates/RNG, text and all other saved fields. It does not save,
replace active state or consume a UI request. Its const model pointer allows
building a destination first. Destroying an unused preparation writes nothing.
Keep it alive across destination-preparation or save failure; publish retry does
not call the factory again. A new explicit prepare call is a new attempt.

[GameSession](../../src/game/game_session.h) is a fixed-address, noncopyable owner.
Views should borrow the owner and query its current state, rather than retaining
model pointers across handoff. Reset frees only active memory, not saved records.
Publishing a preparation:

1. Checks cancellation, consumption and full content/state validity.
2. For restored state, freshly loads the bound store and compares its canonical
   encoded state with the original baseline. Missing/newer or same-generation field
   edits fail as stale. Current recovery status is returned. Restore writes nothing.
3. For new state, calls bound storage save on the retained candidate. Only successful
   storage advances generation. A failed save leaves the candidate and old active
   model intact, ready for explicit retry.
4. Moves the already allocated model into live ownership and consumes the preparation.
   No allocation or validation follows a successful save. Publishing it twice fails.

Cancellation is checked during preparation and before publication commit. Once
storage starts, successful publication completes; it is not reported cancelled
with a newly committed record left behind. The owner and preparations are confined
to the main thread. Existing quiescent storage, ACL and durability limits still apply.
The caller must install its already prepared destination through a nonthrowing
handoff after publish. Frontend integration will establish that boundary in M9c2.

## Rules, formats and probe

Starting values/rules remain in the selected initializer/date behaviors and catalogs.
Restore does not activate them. The disconnected home route is the native/source
open invariant enforced by C++; it is distinct from stored route decoding and from
later user connection rules. No new game rule, display text, host, feature, provider
state, Lua/runtime/base version or wire format is introduced. Base 0.20.0/runtime v20,
API 1, HESESS01/HEONBD01 and dependency/toolchain pins remain fixed.

The installed storage probe adds --open with a mask/seed argument pair. They are
used only when state is absent. It prepares localized inspection before publication,
then opens an owned session and reports created/restored, recovery and cleanup.
Restoring with a nonexistent mask and invalid seed proves those inputs stay lazy.
The probe's owner lives for that invocation; the application still stops at its
existing startup-unavailable feedback until a real boot destination is implemented.

## Checks and remaining work

C++ checks cover abandonment, cancelled preparation/publication, invalid factories,
failed first-save retry, old live-state preservation, move-only preparation lifetime,
store binding, single consumption and reset without deletion. Newer and same-generation
saved edits reject stale preparations. Restores preserve boot/saved-route/model data
while resetting only the live connection, and rewrite no records. Existing storage
checks continue to exercise real POSIX partial-write failures.

Python independently constructs saved values and checks lazy mask/seed handling,
one initial delivery, locale-independent state, route reset/recovery, hard errors
before creation and custom startup modules that throw without being executed.
See [historical slice log](../STATUS.md#historical-checks) for exact final builds/install checks and tested
platforms. Next wire the stable owner and retained preparation into frontend boot,
then M7c3 resume routing. Clock advancement, autosave/logoff, native world side
effects, tutorial/task execution and desktop consumers remain subsequent work.
