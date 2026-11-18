# Player links and balance policy

## Native arithmetic and retained history

This uses the [verified Player financial identity and account-list mapping](player-financial-accounts.md#native-contract):
`/Users/alex/Uplink.gpr`, `/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base
`0x08048000`, SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Read-only follow-up retains revision `1792877132011:770c9b27:4`, unsaved false.
No native execution, annotation or binary mutation was performed.

Person::GetBalance at `0x081642c0` starts a zero accumulator, visits the saved list
in order and resolves every account. A missing result takes the assertion branch
at `0x08164345`. The instruction at `0x08164322` reads the raw account balance at
+0xcc; `0x0816432b` adds it into a four-byte accumulator. The returned EAX comes
from that accumulator. This is signed-int32 wrapping, without a money cap or loan
subtraction. The obituary's later cap belongs to its separate calculation rule.

Person::Save/Load at `0x08163d60`/`0x08163f10` retain the account-reference list.
Default preparation must therefore preserve known saved order and values. The
native loader is not evidence for how to upgrade a standalone save that omitted
those references.

## Selected policy and C++ boundary

The new world.player-financial behavior has separate prepare and balance calls,
using a fresh selected instance for each query. It is game logic; it adds no UI
flow or presentation hosts. C++ captures immutable typed observations, checks
indices and ownership, validates complete candidates and leaves publication with
the caller. Query failure or cancellation discards private link changes. It does
not silently activate the base rule after a replacement fails.

The default prepare policy captures missing references from the known financial
graph, while leaving known order intact. In a valid body-39 graph, additional
Player-owned values require known complete references already. An unknown list
can therefore have only the existing current alias available, or no declared
Player bank at all. Capturing that alias is an explicit standalone compatibility
policy. It does not infer missing transactions, loan terms, progress or bank data.
Unknown financial worlds and prepared worlds without a Player bank remain unknown.

The balance operation requires known financial/link history. It sums linked raw
balances with a wrap after each addition, matching the native instruction width.
It neither subtracts loans nor caps the total. There is no fallback to the primary
account when link history is unknown. A replacement may choose a different total
or reorder the complete reference list; those are custom rules, not native parity.

The [C++ owner](../../src/game/player_financial.h) and
[default script](../../packs/org.hackerelite.base/scripts/player_financial.lua)
use the same public selection path described in the
[canonical policy contract](../content/financial-world.md#selected-player-links-and-balance). Account observations always read the captured
input, including after private writes. A write identifies an existing Player-owned
account; it cannot create money, credentials, banks or additional account values.
Full coverage and the current-alias constraint remain C++ integrity requirements.
No RNG, clock, storage, connection or UI operation is exposed. VM locals are not
persistent provider state.

[The focused check](../../tests/player_financial.py) covers the default and custom
policy, saved link order/reselection, input-only observations, signed overflow,
wrong phases/indices/results, partial/duplicate/late writes, module-load calls,
instruction limits and cancellation. Normal opening invokes selected preparation
after financial-world preparation; its check covers primary-link capture, a
prepared-empty world, new/legacy opening and changed-provider no-write restoration.
Live additional-account consumers and terminal publication remain separate work.
