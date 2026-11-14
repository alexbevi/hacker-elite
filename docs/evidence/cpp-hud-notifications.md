# C++ Desktop notifications, L1d3

## Native and source contract

Read-only checks on 2026-11-07 identify `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default, gcc, base 0x08048000 and 6,710 analyzed
functions. Project/open-program metadata, Program Information and PID 9614's
Uplink.rep handles agree. Imported and disk SHA-256 match:
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Fresh function reads retain saved revision 1792877132011:770c9b27:3, unsaved=false.
Manager status/instances/doctor respond; doctor retains the known basename/path
mismatch while exact-path MCP reads succeed. No repair, Ghidra mutation or native
runtime execution is performed.

| Fresh native read | Adopted notification contract |
| --- | --- |
| HUDInterface::Update 0x0806a710, mail loop | Missing mail controls start at 222,H-41,24x24, move to W-30-index*30 over 1000 ms and request newmail.wav. Existing mail slots keep geometry. Remove excess trailing controls. |
| Same Update, mission loop | Missions follow mail. Missing controls use 1000-ms arrivals and the same sound. Existing missions reflow over 300 ms only when displaced and no movement remains active. Reflow does not request a sound. |
| HUDInterface::EmailClick / MissionClick 0x0806bf90 / 0x0806be50 | Validate live slot; remove an absent entry's control. Clicking the selected icon requests local zero; another requests mail screen 8 or mission screen 10 with that index. |
| HUDInterface::EmailHighlight 0x0806c530 | Resolve current subject/sender and assign the quoted subject, From quoted sender pattern before shared highlight. |
| HUDInterface::MissionHighlight 0x0806bd30 | Resolve current mission description before shared highlight. |
| SgPlaySound 0x08173680 | Return when uninitialized; cache successful WAV loads; use volume 32 and an automatic channel once with zero loops. Failed loads return uncached. The bool argument has no effect. |

[Toolbar evidence](cpp-hud-toolbar.md) retains stored binary32 movement rates,
truncated displacement, selected-image swapping and drawing. [Earlier notification
sound evidence](notification-sounds.md) retains the native 32/128 quarter-gain
mapping and shared executor difference: native failed loads can retry, while
standalone remembers unavailable keys once. Integer caller UI milliseconds and
wrap/prestart guards remain standalone conventions; fractional-time parity is
not established.

[The source comparison](../source-revisions/2026-11-07-cpp-hud-notifications.json)
records unchanged HUD/header, animation, audio, Desktop and session inputs.
Source initial creation refreshes rows; later refresh runs while unpaused.
Mail precedes missions, fixed movement/toggle/cues match this contract, and
Desktop supplies separate consumers. No source implementation is imported.

## Standalone ownership

HudNotifications now owns fixed 1000-ms arrivals, 300-ms deferred mission reflow,
selected-icon toggle and one sounds/newmail.wav cue at 0.25 gain per new control.
There is no VM, behavior lookup or custom notification UI/audio hook. Generic
catalogs, the typed subject/sender pattern and saved producer-scoped SessionText
retain their C++ text paths. Translation-only contributions preserve gameplay
identity and fixed input/movement behavior.

Kind/index/persisted-ID and bound GameSession revision guard callbacks, selection,
views, pending requests and sound drain. RNG state does not identify ownership.
Compaction rebinds slots without moving surviving mail. Shared modals block input;
UI movement continues while paused. Refresh retains its positive-speed gate.
Missing lower controls recreate with arrival cues, even when their items already
exist. Consumers still prepare actual destinations before acknowledging selection.

New rows, text and cue commands preflight before registration. Preparation errors
preserve accepted rows and state. Later refresh/text/queue failure discards pending
navigation and undrained audio, retains accepted movement and stops further actions for this
owner with common feedback. No default fallback exists. Cancellation closes only
owned feedback and removes only owned controls; replacements and unrelated
header/dialog registrations survive.

The 512-command queue and two 256-entry list bounds remain. Commands wait for
publication/start; boot-save retry keeps prepared commands without replaying
arrival. Restoration creates new controls and cues. Reflow, compaction, ordinary
refresh and selection do not replay cues. Shared EffectPlayback retains cache,
voice/mute/master behavior. No message delivery, mission execution, game-clock,
RNG or save mutation is added.

desktop.notifications, both notification feature flags and duration/activate/
arrive/open/close/show_message/play_sound retire under base 0.77.0/runtime v77.
Twenty-two modules remain: four game rules/data, sixteen pending C++ controllers/
services and two mixed cases. v76 sessions reject unchanged without conversion or
save wire/schema change. No game rule or persistent provider state is added.

## Verification boundary

The contracts retain synthetic SDL input/pixels, ordering/movement, selected image
swaps/clipping, live hover, compaction, stale identity/publication, paused refresh,
cancellation, queue capacity, dummy-device PCM and Frontend save-retry/restore.
French/pseudo text, failed generic tooltips and late mission-text preflight replace
obsolete custom UI/audio cases. Late failure checks no partial row/cue publication,
no storage/state change, pending-request discard and accepted movement completion.

[historical slice log](../STATUS.md#historical-checks) records exact builds, focused checks, install/app
lifecycle and old-session rejection. These checks do not establish native
interactive/full-retail, physical input/IME/audible output, fractional-time,
whole-language or other-platform parity. Recurring custom gameplay/save/reload
acceptance remains separate and open.
