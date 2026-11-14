# Onboarding and session migration audit

This audit checks M8 and M9 against the plan at implementation checkpoint a407aaf.
The accompanying regression adds a second frontend process that reopens records
created through the first process's UI. Production code and content are unchanged.

M8 and M9 meet their local migration contracts for the supported source model:
scripted onboarding, engine-created state, checked publication, boot, clock and
save triggers. This does not accept audio, other platforms, native saves, persistent
Lua mission state or full-world simulation. Their boundaries are listed below;
none is inferred from a green build.

The [source comparison](../source-revisions/2026-11-04-onboarding-session-audit.json)
checks the current SessionState fields, open/save/logoff/clock boundaries and source
serializer at clean HEAD 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. The source's
Common binary serializer includes a version-1 date conversion. That converter is
not imported into the standalone identity-bearing JSON format. Native findings
come from the linked slice evidence; this verification-only audit makes no fresh
Ghidra or native-execution claim.

## M8 requirements

| Plan requirement | Implementation and evidence | Result |
| --- | --- | --- |
| First-time loading and connection presentation | Selected loading Lua, scene/dialler mechanisms and catalog text. [Initial timing](initial-loading.md), [scene](loading-scene.md), [dialler](loading-dialler.md); initial-loading-contract covers strict clocks, cancellation and custom errors. | Covered locally |
| Public-server pages | Selected About, menu and membership providers. Their contract tests cover text, transition order and removal. [About](public-server-about.md), [menu](public-server-menu.md), [membership](public-server-membership.md). | Covered locally |
| Registration validation and field ownership | Shared Unicode editor and selected registration rule; accepted drafts do not publish profiles. [Registration](registration.md), registration-contract and configured-input-contract cover validation, retry and disposal. | Covered locally |
| Location selection and checked checkpoint | Shared selected coordinate data, ordinary/DEFCON maps, staged request and identity-bearing HEONBD01 publication. [Map](gateway-map.md), [publication](gateway-publication.md); gateway-selection-contract and onboarding-profile-contract cover failure/retry and schema/content identity. | Covered locally |
| Gateway connection and completion | Selected explanation/movement/dialling, completion record before startup, retained retry. [Explanation](gateway-explanation.md), [connection](gateway-connection.md), [dialling](gateway-dialling.md), [completion](gateway-completion.md). | Covered locally |
| Native timing, retry and cancellation | The named UI tests check strict/equality/wrap/late-update branches, prefix/reveal order, failed preparation, host-effect staging and retained candidates. Native anchors and deliberate source differences are in each evidence record. The fast restart fixture does not replace those timing checks. | Covered for the recovered contracts |
| Restore supported onboarding after process restart | startup-routing-contract now starts a second executable process. It returns from saved first-time loading, selects the UI-generated agent and reaches the saved gateway explanation without creating a session or changing profile bytes/mtimes. | Covered by a fresh frontend process |
| First-time preference persistence | Selected choose/after policy, checked application store, explicit login override, queued retry and retained destination after settings failure. [Startup](startup-routing.md), [storage](firsttime-preferences.md); startup-routing-contract/preferences-contract. | Covered locally with explicit isolated directories |

## M9 requirements

| Plan requirement | Implementation and evidence | Result |
| --- | --- | --- |
| Port the supported GameSession model | SessionState retains gateway/software/account, hosts, routes/codes, messages/missions, draft, ratings, date/RNG, generation and boot state. Record tests round-trip populated values and reject invalid references/types. [Creation](session-creation.md), [records](session-record.md). | Covered for the source model |
| Preserve initialization and seed/clock behavior | Selected date/location/initialization providers; owned portable RNG and validated complete candidates. Independent Python fixtures predict outputs, and failures retain caller data. [Calendar](game-calendar.md), [date](session-start-date.md), [creation](session-creation.md), [clock](session-clock.md). | Covered for supported initialization/no-next-event clock |
| Support engine-created saves or a converter/version transition | HEONBD01/HESESS01 are engine-created formats. Legacy/native/unknown formats and incompatible gameplay versions reject without rewrite. The plan's engine-created-save alternative is delivered; conversion is not. | Engine-created alternative covered; converters unsupported |
| Validate before replacing live state | prepareSession reads before create, retains a private candidate, and rechecks before publication. Boot completion preflights Desktop and saves before transfer. Stale/canceled/failed writes preserve existing ownership. [Opening](session-opening.md), [startup](session-startup.md), [Desktop](desktop.md). | Covered locally |
| Persist pack/provider identity and schema metadata | Nested checkpoint identity stores the resolved canonical gameplay record, SHA-256, provider/schema metadata and diagnostic releases. Schema identity changes fail. This metadata is not a serialized Lua heap. | Covered; nonempty required provider state is rejected |
| Check missing/changed content, version transitions and catalog-only changes | session-record-probe tests changed/missing gameplay, changed catalog text, diagnostic releases and modules that throw if initialization runs. onboarding-profile-contract checks schema changes and refuses relabeling legacy data. Installed v31 checks reject preceding v30 records before absent-mask/invalid-seed work. | Compatibility and rejection covered; no migration function claimed |
| Checked publication, write failure and retry | Two-slot generations, selected-slot preservation, checksum-damage recovery, hard incompatibility errors, partial-write injection, stale checks and explicit retry. [Storage](session-storage.md); session-storage-contract and session-opening-contract. | Covered locally; quiescent storage required |
| Restart without double initialization | The new second-process check loads a UI-created completed session with the generation mask absent. It compares the complete encoded live model with the first process's saved model, enters Desktop without boot and preserves every profile/session byte and timestamp. Existing opening/record tests additionally forbid factory/initializer/date/delivery execution. | Covered by independent process and focused unit contracts |
| Gateway boot and handoff | Selected boot checks, prepared destinations, saved bootComplete, retained retry and ordinary booted Login -> Links restoration. [Boot](gateway-boot.md), [Desktop](desktop.md), [booted restore](booted-restore.md). | Covered locally |
| Existing save consumers | Checked logoff, selected real-time autosave, F12/save-and-quit and OS/window close preserve active owners on failure. [Autosave](session-autosave.md), [exit](session-exit.md); dedicated lifecycle tests. | Covered locally |

## What the second-process check establishes

The first subprocess uses the real Frontend registration/gateway/session/boot/logoff
consumers with authored assets and explicitly selected fast handoff/connection/boot
providers. It snapshots the selected checkpoint and completed-session directories
into separate disposable roots. The completed model is encoded as a private
expectation; credentials never enter normal output.

After that process exits, the driver launches the same contract executable with
--resume. It creates new SDL, resource, content and frontend owners. With the world
mask temporarily unavailable, it restores the selected checkpoint to explanation
and the completed record to Desktop. Python independently compares the before/after
file bytes and nanosecond mtimes. Selected-stage explicit Return correctly clears
its preference flag; the already-false completed flag is not rewritten.

This is a fresh process running the production frontend, not the installed app's
full interactive event loop. The existing driver separately exercises installed
main startup/close and login override. Neither result proves physical input,
native executable parity, audio, power-loss recovery or unsupported save import.

## Remaining boundaries

- All current default providers declare null persistent state schemas. Lua locals
  describe transient flows and reset on restore. Required provider state cannot
  be saved/restored; records reject it explicitly. Future persistent mission
  APIs need export/import, validation, wire/version changes and migrations.
- Engine-created saves satisfy the plan's save-format alternative. Native saves,
  source-owned legacy profiles, older gameplay identities and unknown versions
  are preserved and rejected. There is no converter, automatic migration or
  promise that editing a header/hash makes those records compatible.
- Full simulation, event scheduling/next-event clamping, tutorial/task/mission
  execution and mail sending are outside the source migration contract. M11/M12/
  M13 still have navigation, inspection and mail work.
- Audio is unimplemented. Timing/content/UI checks accept no audible result.
  M10 must wire effects/music and check audible output separately from PCM and
  lifetime results. M8/M9 local acceptance does not close that dependency.
- Linux/GCC and Windows/MSVC jobs are configured but not locally executed.
  Apple Silicon, minimum compilers, default OS preference-directory execution,
  physical input/IME and whole-language/visual parity retain their M14 gates.
- Profile/session storage remains single-writer and does not promise fsync,
  cross-process locking or power-loss durability. Preferences and world records
  publish separately; a failed settings write never rolls back a committed world.

Current build/install/backend checks and exact commands are recorded in
[historical slice log](../STATUS.md#historical-checks). The earlier full suite at a407aaf and its final
focused checks remain evidence for unchanged production behavior. This test-only
audit reruns the affected startup/record/storage/open/restore contracts. It adds
no runtime/base version or gameplay fingerprint change.
