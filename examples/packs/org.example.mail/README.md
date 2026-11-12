# Training mail rules

This authored replacement adds training@example as a known mailbox. Successful
file submissions pay 25 credits, add five Uplink score points, set rank 3 and
send one training response. It uses the selected file evaluator, so replacing
file acceptance still changes the result. The test machine is targetable, so completion hides its marker while retaining
the saved link. Initial scores use the Uplink rank index and zero Neuromancer points. These are custom choices, not native behavior.

The example uses the same four exports and validated candidate operations as
the base provider. It installs with the other examples. After a dev build/install:

```sh
python3 tests/world_mail.py build/dev/world-mail-contract \
  out/dev/share/hacker-elite/icu/icudt79l.dat \
  out/dev/share/hacker-elite/packs/org.hackerelite.base \
  --example out/dev/share/hacker-elite/examples/packs/org.example.mail
```

These are rule and prepared-world backend checks. Body 7 stores queues/scores/
claims and deferred response references. Session preparation initializes missing
facts through selected rules; prepareWorldUpdate stages delivery and commitSecurity
publishes it once. Desktop notification preflight and Send remain pending; loading
the pack alone does not yet submit an in-game mission. C++ continues to own navigation and presentation. No provider locals
are persistent mission state.

See [the API](../../../docs/CONTENT_PACKS.md#mail-routing-and-result-candidates)
and [native evidence](../../../docs/evidence/mission-mail.md).
