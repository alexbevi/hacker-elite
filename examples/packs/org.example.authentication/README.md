# Custom remote authentication

Enable this pack explicitly with `--pack DIRECTORY`. It replaces
`org.hackerelite.base:world.authentication` through the same public API as the
default provider.

Internal Services still accepts the current agent's registered credentials,
but grants security 8 and denies hardware purchases and administration. On the
test machine, this example accepts `tester` / `practice`, grants security 7 and
permits files/console while denying logs. These are deliberate custom rules,
not recovered native behavior.

The v2 credential query and login share the same account lookup. Tools receive
these custom credentials/security values instead of the default records, without
being granted access by the query. Screen difficulties remain 300/30.

The C++ welcome, UserID and menu views are unchanged. Permission controls do not
implement their destination pages. Authentication is transient: disconnect,
reconnect or restore revokes the grant. This example has no persisted rule state
and does not demonstrate recurring saved-game consequences. See
[the public contract](../../../docs/CONTENT_PACKS.md#remote-authentication-and-permissions).
