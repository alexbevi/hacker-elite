# Training mail rules

This authored replacement adds training@example as a known mailbox. Successful
file submissions pay 25 credits, add five Uplink score points, set rank 3 and
send one training response. It uses the selected file evaluator, so replacing
file acceptance still changes the result. Initial scores use the Uplink rank
index and zero Neuromancer points. These are custom choices, not native behavior.

The example uses the same three exports and validated candidate operations as
the base provider. It installs with the other examples. After a dev build/install:

```sh
python3 tests/world_mail.py build/dev/world-mail-contract \
  out/dev/share/hacker-elite/icu/icudt79l.dat \
  out/dev/share/hacker-elite/packs/org.hackerelite.base \
  --example out/dev/share/hacker-elite/examples/packs/org.example.mail
```

These are candidate checks. Body 7 can store queues/scores/claims and deferred
response references. Selected fact preparation, live delivery, Send and result
publication remain pending; loading the pack does not yet award an in-game
mission. C++ continues to own navigation and presentation. No provider locals
are persistent mission state.

See [the API](../../../docs/CONTENT_PACKS.md#mail-routing-and-result-candidates)
and [native evidence](../../../docs/evidence/mission-mail.md).
