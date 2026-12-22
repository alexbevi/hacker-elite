# Presentation interface plan

Apply one verified slice at a time. Use the [C++ design guidance](../AGENTS.md#c-design-and-readability)
and preserve the [publication contract](../ARCHITECTURE.md#state-and-publication).

Give password entry and high-security transitions named sources for live
requests, prepared connections and pending grants. Verify stale-source
rejection, rollback and the accepted route.
