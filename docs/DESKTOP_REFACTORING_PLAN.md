# Desktop refactoring plan

Take one reviewable slice at a time. Follow the
[C++ design guidance](../AGENTS.md#c-design-and-readability) and the
[publication contract](../ARCHITECTURE.md#state-and-publication).
Keep preparation, state commit, control retirement and cue publication in
their observed order. Remove each item when its acceptance checks pass.

1. **Input and request handling.** Give the active page responsibility for
   extracting requests from authentication, forms and pages that publish
   session changes. Keep input phases and request precedence explicit. Verify
   replacement during input, modal focus, shortcuts and retained LAN handling.
2. **World update presentation.** Isolate affected-view preparation around the
   existing checked acceptance. Verify rejection, terminal saves, authentication
   revocation, and updates to remote views and notifications.
