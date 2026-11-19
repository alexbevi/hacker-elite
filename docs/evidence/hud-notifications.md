# Prepared HUD notification rows

M11a2b prepares ordered mail/mission icons, localized hover and selected Lua
open/close intents. No detail pane or completed desktop is published here.

## Native and source evidence

Fresh manager status/instances/doctor and PID 9614 Uplink.rep handles identify
`/Users/alex/Uplink.gpr`. Exact MCP project/program metadata identifies
`/Linux/uplink.bin.x86`, x86:LE:32:default, gcc, base 0x08048000, 6,710 analyzed
functions. Imported and freshly hashed on-disk SHA-256 agree:
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Reads use saved revision `1792877132011:770c9b27:3`, unsaved false. Doctor retains
the known basename/exact-path mismatch; exact MCP calls succeed. Qualified names
were interpreted as address spaces by get_functions, so reads use verified entry
addresses. No native runtime execution or Ghidra mutation was performed.

| Fresh native function | Recovered contract |
| --- | --- |
| HUDInterface::Update, 0x0806a710 | For each message slot, recreate a missing control at 222,H-41,24x24 with email images and Read this message. Move to W-30-index*30 over 1000ms; existing mail slots retain geometry. Remove excess trailing controls. |
| Same Update | Missions follow all mail. New icons use mission images, View this mission and 1000ms arrival. Existing missions move over 300ms only when x differs and no animation is active. Both new kinds request sounds/newmail.wav. |
| HUDInterface::EmailClick, 0x0806bf90 | Parse slot, validate live list index, warn/remove an absent control. Same selected control opens local none; another requests screen 8 with index. |
| HUDInterface::MissionClick, 0x0806be50 | Equivalent mission-list validation/toggle, using local screen 10. |
| HUDInterface::EmailHighlight, 0x0806c530 | Resolve live subject/sender and build quoted subject, From quoted sender; assign tooltip then call shared highlight. |
| HUDInterface::MissionHighlight, 0x0806bd30 | Resolve live mission description, assign tooltip then highlight. |
| HUDInterface::HighlightToolbarButton, 0x0806b8e0 | Store selected control name and swap normal/highlight/click to original click/click/normal. |
| EclRegisterMovement overloads, 0x081788e0 / 0x08178870 | Adapt normal movement to the shared animation mechanism and preserve current dimensions. |
| imagebutton_draw / Image::Draw, 0x08055b00 / 0x08175530 | Clip to bounds, select physical-state image and copy RGBA with blending disabled. |

The [existing movement evidence](hud-toolbar.md) establishes stored binary32 rates,
truncated displacement before adding origin, zero-to-one normalization and
finishing at duration equality. This component uses that same adapter convention.
[Clock evidence](session-clock.md) records the Game::Update positive-speed gate;
source HUD::update also refreshes only while unpaused. UI movement is serviced
independently. Fractional native accurate time is not reproduced by caller uint32
milliseconds; the half-range prestart/wrap guard is a standalone convention.

Notification refresh creates each missing slot independently of old count.
Desktop forwards pane requests; control retirement and motion follow UI owner
lifetime. Arrival cues have a separate publication/playback contract.

### Arrival publication timing

Read-only recovery on 2026-11-16 reverified the same reference at revision
1792877132011:770c9b27:4, unsaved false. BBSScreenInterface::AcceptClick
(0x0808b7f0) gives the mission to the player before HUDInterface::Update creates
its icon and requests newmail.wav. EclRegisterAnimation (0x08178450), reached
through EclRegisterMovement, reads accurate time when registering the movement.
The one-second arrival therefore starts after admission work, not at the input
event that requested it. Acceptance adds a mission icon; it does not add an email.

Prepared standalone notification changes retain their origin through preflight
and commit, then start new arrival/reflow clocks on the first HUD update. Earlier
active motions retain their clocks. This prevents expensive world preparation
from consuming an arrival before the first displayed frame. Automatic admission
also compares captured world values directly, ignoring only storage generation;
semantic validation remains at preparation and save encoding stays in persistence.

The board-page regression delays the first post-admission update by 1500 ms,
then checks origin, midpoint and the full 1000 ms arrival. It reproduced the
instant-snap failure before the fix. Existing HUD movement/pixel and sound checks
retain ordering, in-flight motion and one-cue-per-arrival coverage. UI v2 records
published arrival counts/cue and motion start identity, geometry, duration and
queued time. V3 records completion elapsed time. These logs omit per-frame motion
and mail content. The checks do not establish physical-input or audible parity.

## Standalone mechanism and policy

[HudNotifications](../../src/ui/hud_notifications.h) borrows stable GameSession,
selected content and desktop-wide controls/dialogs. It prepares from a candidate
before publication, decodes six images and preflights new-row text, durations and
registration conflicts before publishing controls. HudNotificationsView prepares
copied textures; rebaseClock before first update changes starts without Lua or
allocation. The desktop owns first-frame preparation, shared input/overlays and
cancellation before another session publication.

Native slot identity is strengthened using the existing standalone persisted IDs.
Callbacks capture kind/index/ID, resolve live state through the owner and reject
changed entries before calling Lua. Bound agent/publication revision prevents another
agent from receiving old actions. A stale callback removes only its own control
and exposes one diagnostic without disabling the provider or showing a modal.
Changed message/mission identities trigger Desktop preflight even when list
counts stay unchanged. Reused slots validate the replacement tooltip before
publication, then rebind their callbacks while retaining geometry and motion.
They do not add an arrival cue. The Desktop reward check covers a completed
mission replaced by a fine, including rollback on unrenderable fine text.

Missing slots can be recreated on an unpaused refresh. Ordinary compaction rebinds
callbacks while retaining slot/control identity and mail geometry. Selection and
pending requests validate index/ID; request consumption checks again. The future
consumer must validate immediately before destination preparation and acknowledge
selection only after success, coordinating it with toolbar selection. No vector
element is retained across an operation. There is no read/unread state.

The retired default Lua
owns arrival/reflow durations and the selected-click toggle through
`org.hackerelite.base:desktop.notifications`. Scoped activate hosts stage one open,
close or provider-scoped message. Successful explicit nil publishes it; silence
suppresses. Bad type/result/scope, duplicate effects, instruction budget, script
failure or cancellation publishes no action and invokes no default fallback.
Runtime failure disables the instance with existing action feedback; prepared
movement can finish. A later failure also discards an earlier queued intent. Reflow
duration failure publishes no partial refresh. Valid
VM locals persist across clicks, but are transient with no save schema. A shared
modal blocks activation. Pending requests cannot be overwritten.

Hover formats current SessionText through its saved producer's catalog authority.
The base ICU subject/sender pattern preserves native quotes with string arguments;
mission hover uses the localized description. Generic tooltips and the pattern
live in base catalogs, including en-xa. Images copy RGB opaquely, selected states
use the native swap and the caller's clip is restored. The owner services/draws
shared overlays once. This code never saves, changes time/RNG, mutates mail/mission
content or creates a fake reader.

Base 0.26.0/runtime v26 add desktop-notifications-v1; preceding v25 gameplay records
reject unchanged. API 1, wire versions, Lua/numeric patches and pins remain fixed.
See the [pack contract](../script-boundary.md#accepted-ownership) and
provenance.

## Checks and limits

Synthetic SDL checks cover overlapping initial controls/newest hit, ordering and
duration boundaries, positive/negative stored-float motion, deferred mission
retargeting, opaque selected/pressed pixels, clip restoration, native quoted mail
and localized mission hover, one-shot open/close, compaction/rebinding, missing lower
slots, stale callbacks/pending requests, paused refresh, wrap/alternate viewport,
shared modal/header ownership, cancellation and unchanged storage.
Custom providers separately exercise suppression, close with explicit argument
assertions, deferred localized messages with retained VM locals, staged error/bad
result/duplicates, forbidden catalogs, instruction budget, zero duration, invalid
range/type, module/duration host scope, missing feature, wrong signature and failed
reflow preflight. Duplicate IDs and late missing assets exercise preparation.

Exact builds, suites, installed-content/renderer checks and platform limits are
recorded in [historical slice log](../STATUS.md#historical-checks). CI adds the built notification harness
against installed base/ICU on the existing three platforms; remote jobs were not
run. Authored fixtures use no retail assets or personal saves. Native runtime,
raster/timing/audio/gameplay parity, CPU/tasks, readers, mission execution, map,
Links, frontend desktop entry and completion save/retry remain unverified or pending.
The source checkout and captured bytes remain unchanged.

## M11a3a lifetime correction

randomSeed stores mutable RNG state and cannot identify session ownership.
Notifications now remain inactive until start() binds GameSession's transient
publication revision. RNG draws preserve pending requests; successful same-agent
publication/reset invalidates them even if item IDs match. A retired view is hidden
instead of falling back to prepared rows. Canceled publication does not increment
the revision. These regressions run with the compact-map slice; see
[compact-map evidence](compact-map.md). Existing Lua exports are unchanged.
