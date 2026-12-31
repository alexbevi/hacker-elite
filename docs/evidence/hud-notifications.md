# Prepared HUD notification rows

This record covers the order, hover text and lifetime of mail and mission icons. See
[notification sounds](notification-sounds.md) for the cue evidence.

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
published cue counts and motion start identity, geometry, duration and
queued time. V3 records completion elapsed time. These logs omit per-frame motion
and mail content. The checks do not establish physical-input or audible parity.

## Standalone mechanism and policy

[HudNotifications](../../src/app/hud_notifications.h) borrows selected content
and desktop-wide controls and dialogs. It owns the published IDs and tooltip
recipes. It decodes six images and checks tooltip formatting and registration
conflicts before publishing controls. HudNotificationsView prepares copied
textures. The desktop owns first-frame preparation, session lifetime, shared
input and overlays.

Callbacks capture kind, index and persisted ID, and validate against the
published rows. Desktop checks the request against the active session before
dispatch. Preflight includes changes to both IDs and tooltip recipes even when
the list length stays the same. Reused slots rebind changed IDs and retain
their geometry and motion without adding an arrival cue. The Desktop reward
check covers a completed mission replaced by a fine, including rollback on
unrenderable fine text.

An unpaused update can recreate a missing slot or start a pending mission
reflow. Compaction retains slot identity and mail geometry. The destination
updates selection after successful preparation, coordinating it with toolbar
selection. Notifications have no read/unread state.

The [pack view](../content/runtime.md#hud-notifications) sets layout and
timing once for both lists. A click can open or close only the captured
entry. A shared modal blocks activation and pending requests cannot be
overwritten. On runtime error the owner clears pending work and reports
failure. Accepted movement can finish. No fallback action runs.

Hover formats current SessionText through its saved producer's catalog authority.
The base ICU subject/sender pattern preserves native quotes with string arguments;
mission hover uses the localized description. Generic tooltips and the pattern
live in base catalogs, including en-xa. Images copy RGB opaquely, the bundled
Lua appearance selects the native texture swap and drawing restores the caller's clip. The owner services/draws
shared overlays once. This code never saves, changes time/RNG, mutates mail/mission
content or creates a fake reader.

## Checks and limits

[Lua tests](../../tests/lua/ui/widgets/hud_notifications_test.lua) cover
routing, layout, timing, cues and selection. The [SDL harness](../../tests/hud_notifications.cpp)
checks overlapping hits, opaque pixels, clip restoration, localized hover,
compaction, stale callbacks, paused motion, clock wrap and cancellation.
A replacement reverses the lists and changes reflow, cues and clicks.
Invalid gain, duplicate controls, missing assets and unrenderable text must
leave existing registrations intact. These synthetic checks do not establish
retail raster, timing or audio parity.

<a id="historical-m11a3a-lifetime-correction"></a>

## Lifetime correction

A random draw changes `randomSeed` without invalidating accepted requests.
Desktop cancels the old notification owner when retiring a session, even
if a reopened session has matching IDs. The compact map checks the
transient publication revision directly. See
[compact-map evidence](compact-map.md).
