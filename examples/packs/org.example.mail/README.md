# Training mail rules

This authored replacement adds training@example as a known mailbox. Successful
file submissions pay 25 credits, add five Uplink score points, set rank 3 and
send one training response. It delegates file acceptance to the selected file
provider. These are custom choices, not native behavior.

New worlds initialize the test machine as targetable, so completion hides its
marker while retaining the saved link. Initial scores use the Uplink rank index
and zero Neuromancer points. Existing saved facts are retained when enabling
this pack; in particular, an already initialized non-targetable test machine
stays non-targetable.

Launch with `./hacker-elite --pack /path/to/org.example.mail`. The pack uses the
same world.mail exports and validated candidate operations as the base provider.
C++ owns the reply composer, Send, notifications, Finance, Status and MailReader.

After a Dev build/install, check the real tutorial submission and restored views:

```sh
python3 tests/tutorial_hack.py build/dev/tutorial-hack-contract \
  out/dev/share/hacker-elite/icu/icudt79l.dat \
  out/dev/share/hacker-elite/packs/org.hackerelite.base \
  --examples out/dev/share/hacker-elite/examples/packs --scenario custom-reward
```

Use the test driver's optional `--retail macos /path/to/game-data` or
`--retail windows-linux /path/to/game-data` for installed retail resources.
The public check creates a disposable default world, enables this replacement,
then uses the actual hack/copy/reply/Send path. The 25-credit payment, Novice rank
and training response appear in the existing views before and after restart.
It preserves saved world facts rather than rerunning initialization. Optional
HE_TUTORIAL_REWARD_CAPTURE writes live/restored view BMPs to an existing external
directory. Backend-only vectors remain available in world-mail-contract.

Queues, claims, scores, payment logs and deferred response references are saved
domain state. Lua locals are not persisted. This one-shot mission result does
not satisfy the separate recurring-gameplay acceptance.

See [the API](../../../docs/CONTENT_PACKS.md#mail-routing-and-result-candidates),
[native evidence](../../../docs/evidence/mission-mail.md) and
[custom acceptance](../../../docs/evidence/tutorial-custom-gameplay.md).
