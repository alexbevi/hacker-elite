# Desktop refactoring plan

Take one reviewable slice at a time. Follow the
[C++ design guidance](../AGENTS.md#c-design-and-readability) and the
[publication contract](../ARCHITECTURE.md#state-and-publication).
Keep preparation, state commit, control retirement and cue publication in
their observed order. Remove each item when its acceptance checks pass.

1. **Remaining navigation effects.** Migrate one family per slice. Handle
   connection completion and disconnection separately from remote authentication,
   including customer bank sign-in. Move remaining remote menu destinations
   into their handlers. Check stale sources, the original dialog owner and
   failed publication for each family.
2. **Local panes.** Make one owner enforce the existing exclusive pane lifetime.
   Keep paired controllers and views together. Verify Memory restore, Compose
   draft retention, and toolbar and notification selections.
3. **Task windows.** Share window selection and construction across launch and
   reopen. Check failure handling, reopen without duplicate controls, and
   independent update and stacking order.
4. **Input and request handling.** Give the active page responsibility for
   extracting its requests. Migrate pages in groups. Verify replacement during
   input, modal focus, shortcut precedence and retained LAN handling.
5. **World update presentation.** Isolate affected-view preparation around the
   existing checked acceptance. Verify rejection, terminal saves, authentication
   revocation, and updates to remote views and notifications.
