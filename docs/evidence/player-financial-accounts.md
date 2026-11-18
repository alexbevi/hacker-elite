# Player financial account references

## Native contract

Read-only recovery uses `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base `0x08048000`, imported SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
The responding revision is `1792877132011:770c9b27:4`, unsaved false. No native
execution or database mutation was performed.

| Qualified function | Address | Observed contract |
| --- | --- | --- |
| Person::GetBalance | `0x081642c0` | Visits the account-reference list at +0xec in list order. Each entry parses a bank/location and account key, resolves BankAccount::GetAccount, asserts a nonnull result and adds the raw balance at account+0xcc with 32-bit arithmetic. |
| Person::CreateNewAccount | `0x08164460` | Resolves the bank computer, creates an account and appends a separately owned bank/key reference string to the Person list. The initial account balance is the wrapped sum of its supplied balance and loan. |
| Agent::CreateNewAccount | `0x08101950` | Calls Person::CreateNewAccount, then gives the resulting account access code to that Agent. |
| Person::SetCurrentAccount | `0x08163860` | Stores the selected list index independently of the account values and full list. |
| FinanceInterface::ClickAccountButton | `0x08068aa0` | Selects another list index, or dials the bank/key at the already selected index. Selection does not replace the full list. |
| WorldGenerator::GeneratePlayer | `0x08155e70` | Constructs Player, assigns protocol name PLAYER and the separate registered handle, and sets current-account index zero. |
| Person::Save / Load | `0x08163d60`, `0x08163f10` | Save/read the current-account index and the separate account-reference list. Failed required reads fail loading. Loading does not reconstruct that list from the currently selected account. |
| Player::Save / Agent::Save | `0x08165ad0`, `0x080ff870` | The Player save reaches Person::Save through Agent::Save. |
| Player::Load / Agent::Load | `0x08165ba0`, `0x081012b0` | The Player load reaches Person::Load through Agent::Load. |
| GameObituary::Evaluate | `0x0805c430` | Obtains Player money through Person::GetBalance before applying the obituary cap and score formula. See the [calculation evidence](gateway-seizure.md#terminal-calculation). |

Thus the selected/current account and a person's full account ownership list are
independent facts. A terminal balance cannot generally be substituted with the
primary account balance. The primary alias in the standalone model must continue
to have one money/log owner when the full list is added.

## Standalone storage boundary

[FinancialAccount](../../src/game/financial_bank.h) now distinguishes three values:
NPC-owned raw data, a value-free alias of the existing current SessionAccount, and
additional Player-owned raw data. The additional value owns signed-int32 balance
and loan plus the existing paired AccessLogBank. It has no fake generated-person
ID, copied credentials or copied current-account values.

Body 39 permits the kind player with number/kind/balance/loan/logs, and optional
financial.player_accounts containing ordered canonical bank/number references.
Missing/null links remain unknown. This connected-session representation requires
a known list to contain 1..256 distinct references, including the mandatory current
alias exactly once. Other references must resolve to Player-owned entries, and
every additional Player-owned entry must be referenced. NPC references continue
to resolve only to their own generated-person accounts. Equal numbers at distinct
banks remain distinct. Invalid, foreign, duplicate, missing and orphan references
reject before state publication.

These are explicit standalone integrity and capacity choices. Empty lists and changing the selected account are outside
this storage boundary. The existing SessionAccount still identifies the current
account; its position in the ordered list is not a second mutable selector.
No default list is inferred for old saves or from the existence of a financial
world. Pure decoding, inspection and saving run no rules, resources or RNG.
Earlier bodies reject the player kind and player_accounts key, including null.
Normal saves emit body 39; the envelope, checksum and slot publication are unchanged.

The financial domain's equality includes these values, so sameWorld and existing
stale/private-candidate guards observe order, ownership, balances and paired logs.
The read-only probes expose known Player references in list order with resolved
balance/loan, without passwords. Current aliases resolve through SessionAccount;
additional values resolve independently through their financial bank.

The C++ raw log mechanism accepts either raw owned kind. Existing Player transfer
commands reject any Player-owned endpoint before activating a rule, retaining the
legal-consequence gate already applied to the current account. Live gameplay opening with additional Player accounts also rejects before rules,
so existing single-account consumers cannot treat the primary value as a total.
Saved terminal reporting remains a separate read-only route. This does not grant
additional-account customer/log UI, transfers, borrowing, creation or withdrawal.
Selected link preparation, linked-balance policy and terminal fact capture still
need their own rule/publication boundary. No Lua host, behavior or VM contract
changes in this slice. Base 0.208.0 retains runtime v200.

## Checks and limits

The financial-bank check covers Player raw extrema/log append, preserved preorder
and failed edits. Record vectors cover unknown/null links, a non-first current
alias, additional accounts at two banks with equal numbers, signed extrema and
paired holes/originals. They check strict new-kind fields, invalid references,
body-38 rejection, the independent current alias and the 256/257-reference bound.

Slot checks include failed publication, retry, stale state and fresh-process
inspection of the same values. The CLI reads those references under both default
and erroring replacement rules, preserving slot bytes/timestamps. Existing financial
world and transfer checks cover affected consumers; Player-owned transfer endpoints
remain unsupported even with a permissive or erroring custom provider.

These are storage/integrity checks. They do not establish a live account-creation
flow, automatic preparation of old Player links, total-balance gameplay, terminal
publication or physical UI/native gameplay parity.
