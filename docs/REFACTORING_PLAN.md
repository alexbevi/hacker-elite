# C++ refactoring plan

Work down the open items in order. Take one independently verifiable change at
a time. For a multi-part item, narrow the remaining work after each commit.
Remove resolved items and keep results in Git. Follow the
[design guidance](../AGENTS.md#c-design-and-readability) and
[focused checks](TESTING.md#select-the-checks).

Keep the [publication contract](../ARCHITECTURE.md#state-and-publication) intact.
Compare observable behavior before changing ownership. Preserve rule selection,
RNG draws, scheduling, callback lifetimes and save compatibility. Separate any
gameplay change from the refactor. Measure latency independently of source cleanup.

## Separate game mechanisms

- **Session ownership.** Route host display and map edits through checked session
  operations. Give remote pages that only observe the session a read-only
  borrow. Check that replacement and cancellation retire callbacks and that
  failed preparation leaves the accepted world unchanged.
