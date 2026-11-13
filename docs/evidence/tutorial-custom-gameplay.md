# Custom mission consequence acceptance

## Contract

T13b selects the existing org.example.mail replacement for
org.hackerelite.base:world.mail through the public --pack path. It uses the same
real hack, File Copier/Memory placement, Mission Reply, attachment and Send as
the native-default walkthrough. No gameplay success, copied file or outgoing
queue is injected by this scenario.

The native baseline remains [the recovered mission handler](mission-mail.md):
the test mission pays zero, writes a bank log, adds one Uplink score point and
produces completion/promotion mail. This acceptance slice changes no default
rule or native mapping. The authored replacement deliberately pays 25 credits,
adds five points, sets rank 3 and emits its own training response. It uses the
selected file evaluator and current C++ validated publication operations.

## Existing-world selection

The disposable profile/world is created and saved under base content, then
opened with the mail replacement selected. This models enabling a mod for an
existing agent. It preserves known native score and non-targetable test-machine
facts; it does not apply the replacement's new-world targetability initializer
to saved facts. All later live mail results use the selected custom provider.
There is no fallback to a default rule after a provider error.

After the native purchases leave 900 credits, the real submitted file earns
25 credits, bringing the balance to 925. The driver checks the custom payment
log, consumed queue, score 6, Novice rank and the single training reply. It opens
Finance, Status and MailReader through their normal controls and checks their
completed captions. Save/restart compares the complete encoded session and RNG,
drops transient tasks, starts a fresh Tutorial and presents those same three
views. Reading the restored views leaves saved files and mtimes unchanged.

The default, pseudo and custom-price scenarios remain separate native/default
comparisons. Custom tutorial objectives/text already use the Finance example in
tutorial-progression and tutorial-replay; they do not substitute for this mission
result. The four-case driver supports --scenario custom-reward for focused
checks. Optional HE_TUTORIAL_REWARD_CAPTURE saves live/restored view BMPs to an
existing directory outside Git.

## Ownership and limits

Lua owns the changed mission payment, score/rank and narrative. C++ owns Send,
notification preflight, state integrity, the three views and storage. This slice
changes tests/documentation and test deadlines, with no production UI edits,
Lua host or signature, pack script/catalog, dependency, provider, fingerprint or
saved-field change. Base 0.121.0/runtime v120 and body 8 remain.

This is one mission result, not persistent Lua-provider state or recurring
simulation. L3's uninterrupted-versus-restored recurring-gameplay proof is still
required. Physical input/listening, missing-row diagnosis, native runtime/raster,
hosted CI and other-OS acceptance remain separate gates. Exact checks are in
[progress](../../PROGRESS.md#t13b-custom-mission-consequences-2026-11-12).
