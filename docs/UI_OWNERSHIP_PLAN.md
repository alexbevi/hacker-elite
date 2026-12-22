# UI ownership plan

Preserve input order, session authority and publication rollback through each
slice. The [architecture contract](../ARCHITECTURE.md#state-and-publication)
describes those boundaries.

1. **Onboarding screens.** Give About, Menu and Membership one active owner.
   Check navigation, control ownership and failed screen preparation.
2. **Retained LAN presentation.** Separate LAN drawing and preview from the
   public service page. Check parked and restored router state.
3. **Status pane inputs.** Pass display state and a current-session check
   explicitly. Check stale callbacks and pane retirement.
4. **Caption publication.** Share the preparation and publication used by
   Hardware and Status. Check cancellation and failed text preparation.
