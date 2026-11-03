# Checked gateway completion

M8b7c consumes the selected rule's completion request with a checked stage-2
companion write. Live state and scene teardown follow successful storage. Failure
keeps selected state/art and explicit Retry; it never replays dialling automatically.
Session startup remains pending with engine Return available.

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

The nine-path [source record](../source-revisions/2026-11-03-gateway-completion.json)
compares these contracts with the immutable inventory and clean source HEAD
`46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e`. The controller's next action opens a
GameSession before choosing boot/desktop. GameSession::open restores a valid session
or creates and persists one before publishing it. Those state/RNG/save dependencies
belong to M9; no placeholder boot/session is created here. Later controller autosave,
preferences and source session serialization remain excluded.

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

`org.hackerelite.base:onboarding.gateway-connection` still uses the same
start/advance() -> nil and request_completion intent. Lua decides when to request
completion; C++ checks identity/storage and commits live stage afterward. Both base
and custom rules use that consumer, with no fallback. A custom request may finish
without default movement; it cannot bypass record validation. The callback ends
before storage, and completion success/failure stops remaining selected work.

Frontend prepares its connected in-memory candidate before writing and swaps it
only after success. LoadingSequence then drops scoped scene/status/dialler/retry
controls and shows saved/pending-startup feedback. Return remains an engine extension
until M9 supplies the prepared session destination. On failure, Retry and Enter
stage one request for post-event consumption, preserve accepted scene/control
identities and do not recreate the VM. Foreign-window keys do not retry. Cancellation
suppresses queued retry work; stale callbacks borrow only weak owners.

Retry label/tooltip are source-engine strings, not native Script93 wording. Other
completion feedback is authored in English and the LTR pseudo-locale under
`gateway.completion.*`. Retry text/layout and tooltip are prepared with the candidate
screen. The old `gateway.connection.completion-unavailable` entry is removed.
[The pack guide](../CONTENT_PACKS.md#implemented-m8b7c-checked-completion) defines
ownership and compatibility. No Lua source, host signature, API, runtime tag, record schema or toolchain/
dependency pin changes. Base 0.18.1 identifies the required UI catalog update.
Runtime v18 gameplay identities remain compatible; a resolved-selection comparison
checks the previous release without the new catalog entries. Catalog changes stay outside gameplay identity.
Schema metadata still does not serialize Lua locals; playable restoration remains M7c3/M9.

## Verification boundary

Storage contracts check independent Python/C++ record encoding/decoding, UTF-8 and
fresh-process connected-stage reads without credentials in output. Cases cover
registration/gateway/gameplay/schema mismatch, legacy protection, missing/nonregular/
corrupt files, unprivileged POSIX write denial, exact-name concurrent completion,
no primary replacement, idempotent bytes/mtime, catalog-only compatibility, permissions
and owned staging cleanup.

Frontend contracts check failure-before-live-commit, retained art/Retry after dialog
close, no automatic replay/write, foreign-window/keypad retry, successful teardown,
one committed outcome, unchanged primary and Return. A custom provider's schema
identity survives completion; pseudo success and Retry rendering use Unicode/fallback
layout. Optional retail checks capture failure/Retry and successful saved feedback
using both resource layouts on the host. PROGRESS records actual commands/results.
No native runtime/raster parity, other-host execution, full-language, audio or session
startup/restoration result follows from these checks.
