# UI ownership plan

Preserve input order, session authority and publication rollback through each
slice. The [architecture contract](../ARCHITECTURE.md#state-and-publication)
describes those boundaries.

Share caption preparation and publication between Hardware and Status.
Verify cancellation and failed text preparation.
