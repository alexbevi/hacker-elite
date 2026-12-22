# UI ownership plan

Preserve input order, session authority and publication rollback through each
slice. The [architecture contract](../ARCHITECTURE.md#state-and-publication)
describes those boundaries.

1. **Status pane inputs.** Pass display state and a current-session check
   explicitly. Check stale callbacks and pane retirement.
2. **Caption publication.** Share the preparation and publication used by
   Hardware and Status. Check cancellation and failed text preparation.
