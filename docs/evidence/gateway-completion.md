# Checked gateway completion

Gateway completion writes the connected checkpoint before publishing the transition. A
failed write leaves explicit Retry available without repeating dialling. See [session
startup](session-startup.md).

## Native and source boundary

Read-only manager status/instances/doctor, PID 9614's Uplink.rep handles and exact
metadata/options/functions verify `/Users/alex/Uplink.gpr`, `/Linux/uplink.bin.x86`,
x86:LE:32:default, gcc, base `0x08048000`, 6710 functions and analyzed state.
Imported SHA-256 is
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Saved revision `1792877132011:770c9b27:3` has no unsaved changes. Doctor retains its
known basename/exact-path mismatch; exact queries succeed. No Ghidra mutation or
native executable run was performed.

Fresh Script93 at `0x0805cac0` restores the diagonal, reveals acknowledgement over
700 ms and schedules Script36 after 3500 ms. Script36 at `0x08060500` removes the
scene, disconnects/resets the player connection, enters its remote location/page 5
and schedules Script40 after 100 ms. Neither establishes a native onboarding-save
format or requests ringout/pickup here. Native startup is deferred, not replaced
with a claimed save operation.

The source engine adds its own persistence boundary before that handoff.
Profiles::completeOnboarding rereads the agent, compares name/password/gateway,
returns success for matching connected state, and otherwise writes stage 2 to `.tmp`.
The `.usr` remains selected and unchanged. Source tests cover open/write/finalize
failures and mismatching/opaque companions. GatewayConnectionInterface preserves
art/status on failure, adds Retry at 270,380,100x20 and forwards Return/keypad Enter
to the same callback. Closing Error leaves Retry. A retry attempts storage only;
updates do not replay phases or retry writes. Success removes scene/status/retry
controls and emits one GatewayConnected request.

Opening restores a valid session or creates and persists one before live
publication. bootComplete then selects boot or Desktop; the UI does not create
a placeholder session to skip those dependencies.

## Storage and integrity

[OnboardingProfiles::complete](../../src/profiles/onboarding_profile.h) accepts a
validated standalone request and rereads the saved record through the existing
reader. Registration and slot/map must match exactly. Canonical gameplay selection,
SHA-256 and state schemas must be compatible; diagnostic releases are excluded.
A legacy record has no identity and cannot be relabeled as standalone completion.
Malformed, nonregular, missing or mismatching inputs leave files and caller data intact.

A matching connected record is idempotent. Otherwise the writer copies the loaded
record, changes stage to 2 and publishes `.tmp` through the same closed-file staging/
hard-link mechanism as initial creation. All bytes and identity metadata come from
the validated saved record; `.usr` is never rewritten. Existing companions are
never overwritten or removed. Concurrent matching publishers may both report success
once the same valid completion is visible. An incompatible winner remains an error.

ReadFailed and Mismatch extend the existing write-result categories. A staging
cleanup error remains separate from successful publication. Entropy does not use
gameplay RNG. POSIX credentials remain owner-only. Existing hard-link requirements,
quiescent-directory/case-alias limits and lack of fsync/power-loss durability remain.
There is no atomic transaction protecting `.usr` from an external mutator between
validation and companion publication. Short-write/close and cleanup failures were
not fault-injected; source backend tests do not establish those standalone results.

## Selected policy, UI and compatibility

The [gateway sequence](../content/runtime.md#connection-sequences) requests
completion with `host.finish()`. [Frontend](../../src/app/frontend.cpp)
prepares the connected candidate and publishes it only after a checked write.
The [loading controls](../content/runtime.md#loading-controls) use the source
engine's Retry position, tooltip and Enter bindings by default. These controls
are standalone extensions to Script93.

A failed write preserves the accepted scene. Closing the error leaves Retry
available. Successful completion removes that button and freezes the scene
during [session startup](session-startup.md). A failure there uses the
startup button and retries opening the session. Foreign-window keys cannot
trigger either operation. Cancellation discards pending actions.

## Verification boundary

Storage contracts check independent Python/C++ record encoding/decoding, UTF-8 and
fresh-process connected-stage reads without credentials in output. Cases cover
registration/gateway/gameplay/schema mismatch, legacy protection, missing/nonregular/
corrupt files, unprivileged POSIX write denial, exact-name concurrent completion,
no primary replacement, idempotent bytes/mtime, catalog-only compatibility, permissions
and owned staging cleanup.

The [gateway contract](../../tests/gateway_connection.cpp) checks the failed
write, explicit retry, unchanged primary, stage transition and Return. A
replacement changes both hit areas and keyboard bindings. The
[sound contract](../../tests/gateway_sounds.cpp) checks cancellation and
startup retry without replay. These synthetic cases do not establish native
raster, timing or audible parity.
