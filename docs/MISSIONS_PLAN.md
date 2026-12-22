# Remaining mission development

See the [capability audit](../AUDIT.md) for playable scope and
[development status](STATUS.md#further-game-development) for priorities.

<a id="implementation-sequence"></a>

## Gameplay priorities

For the selected behavior, name the player action, expected result and saved
continuation. Record any missing input before claiming native fidelity. Use the
[mission contracts](content/missions.md) and [focused checks](TESTING.md).

<a id="open-work"></a>

## Open verification

| Comparison | Missing input and acceptance |
| --- | --- |
| Retail GrandTour | Record a player-operated launch from the earned assignment. Compare assignments, infections, deadlines, settlement and the outcome after reopening. The [standalone victory](evidence/ordinary-missions.md#macos-grandtour-victory) and [saved defeat branch](content/sessions.md#revelation-deadline-and-counterattack-recovery) give comparison points. |
| Legacy inbox ordering | Capture arrival order before saving a notice and pending submission for the same time and recipient. Body 42 can encode either order identically. See the [storage contract](content/npc.md#non-player-incoming-mail-storage) and [known-order replay](evidence/ordinary-missions.md#compound-act-4-replies-after-native-inbox-reload). |
| Stock kind-7 LAN File Server | Find an unstaged retail save with an assigned entry page. Capture the graph and route, enter with the saved permissions and check where Close lands on the same map. See the [profile inventory](evidence/ordinary-missions.md#locally-saved-macos-profile-inventory) and [staged Guest controls](evidence/ordinary-missions.md#macos-file-server-controls-after-reload). |
| Initial mission generation | Capture ordered employer slots and bank accounts immediately before the attempt, then compare ordered RNG requests under a shared sample stream. See [opening and live scheduler](#native-fidelity-gates). |

For other guarded LAN routes, compare the
[saved graph and reachable path](evidence/session-start-date.md#comparing-saved-lan-graphs-and-guarded-reach).
Include the active node, staged hops and retained page in
[LAN entry checks](content/authentication.md#external-lan-router).

## Mission families

- **Generation.** Compare remaining no-offer branches for employer draws,
  same-owner declines, starter redraws and world changes retained on failure.
  Preserve unsupported branches' probability. See the
  [dispatch evidence](evidence/ordinary-missions.md#where-offers-come-from),
  [weighted endpoints](evidence/ordinary-missions.md#weighted-no-offer-endpoints-across-builds)
  and [scheduled generation contract](content/mission-scheduling.md#scheduled-world-events).
- **Admission and continuation.** Check board visibility, Accept, Contact, failure,
  expiry and NPC uptake for the affected offer and deadline. Follow the same ID
  through the assignment or queue and next saved boundary. Use the
  [account-change journey](evidence/account-change-missions.md#generated-paid-ui-continuation),
  [ordinary generation cases](content/mission-generation.md#ordinary-generation-context)
  and [career checks](testing/recipes.md#career-progression).

## Native fidelity gates

- **Opening and live scheduler.** Compare construction, warm-up, registration and
  live updates at the same boundaries. Record the build, stream, adapters,
  scheduler passes and save/reopen point. Linux and macOS use different stream
  handling. The [seed-7 first-offer comparison](evidence/session-start-date.md#seed-7-initial-board-and-first-tracetransfer)
  shows why equal seeds and type-only substitution leave the constructor
  comparison open. Align the pre-attempt state first, then compare request bounds
  and results with the [opening probe](TESTING.md#compare-opening-generation-requests).
  A draw span alone cannot isolate the first differing request. See
  the retained Linux runs for [seed 7](evidence/session-start-date.md#seeded-linux-registered-ticks-through-act-6)
  and [seed 123456](evidence/session-start-date.md#independent-linux-unaligned-ending-at-seed-123456),
  plus the [remaining breach inputs](evidence/session-start-date.md#matching-the-three-confirmed-breaches).
- **Campaign callbacks.** Check remaining NPC actions, objectives, replies, grants,
  program handoffs and ending variants at their triggers and saved boundaries.
  For each affected callback, verify both equal-date orders against the nine
  ordinary notifications after reload. Check person and computer updates,
  investigator selection/birth, and logs where the callback changes them.
  See [opening callbacks](evidence/session-start-date.md#opening-notifications-and-object-updates),
  [scene queues](content/sessions.md#campaign-scene-queue) and
  [endings](content/sessions.md#selected-campaign-endings).
- **Recurring rules.** Run the
  [default and custom gameplay checks](script-boundary.md#required-gameplay-acceptance)
  for a new recurring family. Verify stale and failed publication when rules
  change multiple owners.
