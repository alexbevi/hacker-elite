# UI ownership plan

Preserve input order, session authority and publication rollback through each
slice. The [architecture contract](../ARCHITECTURE.md#state-and-publication)
describes those boundaries.

1. **Task-window servicing.** Share update error handling and inactive-window
   retirement. Check service order, stacking and failing callbacks.
2. **Onboarding screens.** Give About, Menu and Membership one active owner.
   Check navigation, control ownership and failed screen preparation.
3. **Retained LAN presentation.** Separate LAN drawing and preview from the
   public service page. Check parked and restored router state.
4. **Status pane inputs.** Pass display state and a current-session check
   explicitly. Check stale callbacks and pane retirement.
5. **Caption publication.** Share the preparation and publication used by
   Hardware and Status. Check cancellation and failed text preparation.
