# Presentation interface plan

Apply one verified slice at a time. Use the [C++ design guidance](../AGENTS.md#c-design-and-readability)
and preserve the [publication contract](../ARCHITECTURE.md#state-and-publication).

1. **Remote presentation.** Share the frame operations with matching contracts.
   Keep typed requests and LAN update order. Check focus, control replacement and
   first-frame preparation failures.
2. **Input and start.** Give compatible page families explicit event and start
   contracts. Check modal priority, retained LAN, task refresh, and the order
   of grant acceptance and activation. Keep distinct phases explicit.
3. **Transition signatures.** Give password entry and high-security transitions
   named sources for live requests, prepared connections and pending grants.
   Preserve stale-source rejection, rollback and the accepted route.
