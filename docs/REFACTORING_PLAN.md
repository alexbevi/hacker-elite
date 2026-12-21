# C++ refactoring plan

Work down the open items in order. Take one independently verifiable change at
a time. For a multi-part item, narrow the remaining work after each commit.
Remove resolved items and keep results in Git. Follow the
[design guidance](../AGENTS.md#c-design-and-readability) and
[focused checks](TESTING.md#select-the-checks).

Keep the [publication contract](../ARCHITECTURE.md#state-and-publication) intact.
Compare observable behavior before changing ownership. Preserve rule selection,
RNG draws, scheduling, callback lifetimes and save compatibility. Separate any
gameplay change from the refactor. Measure latency independently of source cleanup.

## Reduce duplication

- **Mail and Mission.** Resolve linked names during preparation in
  [MailReader](../src/ui/mail_reader.cpp) and [MissionPane](../src/ui/mission_pane.cpp).
  Neither pane should own a host collection. Preserve captions, code order,
  stale selections and failed preparation in both pane contracts.
- **SDL rendering.** Share the repeated render-state guard across task windows,
  voice analysis and the expanded map. Consolidate clip-only guards separately.
  Check nested clipping, restoration on early exit and affected drawing cases.
- **File tools.** Replace the identical [presentation commits](../src/ui/file_tool_window.cpp)
  with one publication interface. Keep task-specific preparation and target
  admission distinct. Check retirement, failed preflight and single publication.
- **Pack requirements.** Consolidate common dependencies in the
  [manifest loader](../src/content/content_pack.cpp). Name the catalog-only
  mission-generation v25 exception explicitly. Check accepted packs, missing
  prerequisites, duplicate features and the adjacent versions.
- **Revelation Tracker.** Remove the [window's](../src/ui/revelation_tracker_window.cpp)
  dependency on application login data. Supply the report separately from the
  controls. Check missing, empty and changing reports, close and selection.
- **Script failures.** Preserve typed failures through [person records](../src/game/person_record.cpp)
  and registration. Then carry failure categories through the
  [Lua bridge](../src/scripts/detail/context.h) independently of diagnostic text.
  Check cancellation, budgets, ordinary errors and private text redaction.

## Simplify Desktop

- **Task windows.** Introduce only the common lifecycle used by
  [Desktop](../src/app/desktop.cpp). Verify drawing and raising across window
  types. Keep specialized update order and tutorial observations intact.
- **Task ownership.** Move ordered window ownership, lookup, rollback and
  retirement into one collection. Check stacking, focus, reopen, failed
  construction and removal during callbacks.
- **Navigation.** Keep [Company Contact](../src/app/company_contact_page.h)
  requests typed through dispatch. Check Back, both phone roles, stale sources
  and rollback. Continue one navigation family at a time, retiring redundant
  staged fields and string conversions as their callers disappear.
- **Session writes.** Move mail deletion and then rankings RNG publication behind
  checked [session operations](../src/game/game_session.h). Reject stale identity,
  route or grant changes. Failed presentation must leave the RNG unchanged.
- **Document panes.** Share caption, scroll and panel mechanics where they agree.
  Preserve reply text, delete, abandonment confirmation and control retirement.
- **Remote pages.** Give registrations, drawing and retirement one active page
  owner. Migrate one family at a time. Preserve retained LAN navigation, overlays,
  focus and source-page recovery when destination preparation fails.

## Separate game mechanisms

- **Lua hosts.** Extract cohesive groups from [plot](../src/game/plot.cpp),
  [world creation](../src/game/company_world.cpp) and
  [mission generation](../src/game/mission_generation.cpp), starting with plot
  news. Keep captures valid through invocation. Compare available hosts by
  version and default and replacement outcomes.
- **Population.** Replace the nested behavior selection in world creation with
  explicit domain selection. Narrow each factory's inputs. Check opening order,
  existing-world preservation, generated records and final RNG state.
- **Saves.** Extract [version selection](../src/game/session_record.cpp) by
  domain. Check combinations of features, exact encoded versions, legacy
  round trips and malformed-record rejection before separating codecs.
- **World updates.** Separate scheduled dispatch from
  [security](../src/game/session_security.cpp), then isolate publication.
  Check ordered events, idle progress, stale worker results and terminal saves.
- **Session ownership.** Narrow the public session interface by caller. Start
  with remaining mutable view access. Keep one authoritative world and verify
  that replacement and cancellation retire all affected callbacks.
