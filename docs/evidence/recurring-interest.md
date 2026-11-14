# Recurring interest acceptance

L3c checks the required recurring gameplay/save/reload/UI boundary using
[native-backed loan interest](loan-interest.md) and the public
[five-credit cap](../../tests/fixtures/rule-packs/org.example.loan-interest/manifest.json).
The default and custom rule use the same selection, activation, world dispatch,
storage and presentation APIs. No production code, Lua API or UI is changed for
this acceptance slice.

## Controlled comparisons

[The driver](../../tests/recurring_interest.py) creates synthetic resources and
disposable profiles. Both runs begin with the same agent, gateway, white placement
mask and seed 12345. One shared ICU/resource owner serves independently owned
content selections, sessions and storage directories. The selected native clock
receives 151-ms steps at speed four; it advances game time rather than the test
writing dates or deadlines. Restarts rebase the wall-clock origin and retain the
same elapsed-time input. This checks simulation determinism, not real time spent
away from the application or physical frame timing.

For each provider, an uninterrupted session and a restarted session cross four
due dates. Both save at matching checkpoints immediately before and after each
event. The restarted branch recreates its ContentSet, GameSession and all rule
VMs through prepareSession/publish. The complete encoded records must match after
every clock/world step and restart, including save generation, profile identity,
loan, messages, RNG, mail identities and both pending dates. Restoring must leave
profile bytes and mtimes unchanged. No completed effect may repeat.

At the second completed charge, only the restarted branch enables a catalog
contributor. Its bank label and notice subject/body change. Gameplay identity and
encoded world state stay equal to the unmodified branch through later events.
Raw sender data remains Uplink International Bank; translated labels cannot
replace that fact.

After the fourth event, the restarted profile directory is copied to a private
process-comparison fixture. The uninterrupted owner continues through events five
and six and writes expected records outside Git. Two subsequent OS processes
resume that copied world, one event per process. Their complete records must
match the uninterrupted snapshots, including generation. This detects dependence
on an old VM heap, retained owner or process globals.

The expected loans after six events are 3050, 3151, 3256, 3364, 3476 and 3591 for
the native-backed default, and 3005, 3010, 3015, 3020, 3025 and 3030 for the
explicit custom cap. Default values follow the recovered binary80/whole-rate
contract; the earlier candidate tests cover its independent arithmetic vectors.
Each event advances the saved monthly deadline once. Interest leaves cash, logs,
missions and RNG unchanged. Notice IDs, captured amounts and processing dates
must retain their order. The selected stateless rules need no provider-owned
counter/schema: the actual owners are the canonical loan and pending deadline.

## Existing UI and failures

The restarted default/custom worlds also enter the real Desktop, open Finance,
dial the account and choose View Account. The existing page must show the retained
loan and APR. While it remains open, selected-clock updates cross a fifth due date;
the existing world path applies the charge and the native account poll refreshes
the value. The latest HUD notification opens the existing mail reader, which
displays the contributed From/subject/body and saved amount. Drawing/presentation
must succeed. A normal save and another fresh session preserve that consequence,
and the same bank/mail navigation displays it again. Connection reset remains
the recovered live-restore policy; this UI check separately compares the durable
loan, deadline, RNG and notice count rather than asserting connected-route parity.

A missing custom pack must reject its saved references without invoking a new
world factory or changing the live session/files. A separately selected faulty
copy of the same custom pack restores the known state, then errors after preparing
its next charge/successor. Neither that candidate nor a default result may publish;
repeated evaluation remains inactive and the original session/files stay intact.

The companion current checks cover contracts already implemented in earlier slices:

- session-record contract/probe: malformed/missing body-9 dates, older unknown
  dates, typed recipe round trips and unsupported required state.
- session-opening contract/probe: selected missing-state initialization, known
  deadline preservation, read-only restore and no regeneration after failure.
- bank-loan-interest/session-interest contracts: schema/signature/host/budget,
  numeric/cancellation, two-pass/order and complete candidate rollback.
- desktop-world/bank-account contracts: collision/glyph/cue rollback, native
  polling and shared rule lifetime, independently of the new comparison.

## Scope

This is the bounded L3 recurring acceptance for one supported account. It does
not establish native executable/raster parity, multi-account economics, full
world simulation, physical input/listening or another platform. Public checks
use synthetic assets and dummy audio; retail assets and personal profiles are
not opened. L4's current inventory and remaining M14/T13c/T5b gates still prevent
retiring either full plan. Exact builds, installed checks and results are in
[historical slice log](../STATUS.md#historical-checks).
