# Presentation interface plan

Apply one verified slice at a time. Use the [C++ design guidance](../AGENTS.md#c-design-and-readability)
and preserve the [publication contract](../ARCHITECTURE.md#state-and-publication).

1. **Remote input.** Give pages that handle input before form dispatch an
   explicit contract. Check modal priority, retained LAN and task refresh.
2. **Page activation.** Share the publication sequence for prepared pages with
   non-throwing starts. Check the order of grant acceptance, activation and
   control replacement.
3. **Transition signatures.** Give password entry and high-security transitions
   named sources for live requests, prepared connections and pending grants.
   Preserve stale-source rejection, rollback and the accepted route.
