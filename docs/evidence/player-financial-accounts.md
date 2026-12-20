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
additional Player-owned data. The additional value owns signed-int32 balance
and loan plus the same mixed SessionAccountLogBank as the current account. It has
no fake generated-person ID, copied credentials or copied current-account values.

Body 39 permits the kind player with number/kind/balance/loan/logs, and optional
financial.player_accounts containing ordered canonical bank/number references.
Missing/null links remain unknown. This connected-session representation requires
a known list to contain 1..256 distinct references, including the mandatory current
alias exactly once. Other references must resolve to Player-owned entries, and
every additional Player-owned entry must be referenced. NPC references continue
to resolve only to their own generated-person accounts. Equal numbers at distinct
banks remain distinct. Invalid, foreign, duplicate, missing and orphan references
reject before state publication.

These are explicit standalone integrity and capacity choices. Empty lists are
outside this connected-session storage boundary; selection uses the separate C++
ownership mechanism below. The existing SessionAccount still identifies the current
account; its position in the ordered list is not a second mutable selector.
No default list is inferred for old saves or from the existence of a financial
world. Pure decoding, inspection and saving run no rules, resources or RNG.
Earlier bodies reject the player kind and player_accounts key, including null.
Normal saves emit body 58; the envelope, checksum and slot publication are unchanged.

The financial domain's equality includes these values, so sameWorld and existing
stale/private-candidate guards observe order, ownership, balances and paired logs.
The read-only probes expose known Player references in list order with resolved
balance/loan, without passwords. Current aliases resolve through SessionAccount;
additional values resolve independently through their financial bank.

NPC accounts retain AccessLogBank. Player accounts share the existing catalog/raw
log mechanism and retain separate owners, receipt projections and paired edits.
Private Player transfer candidates support Player-owned endpoints and compose
selected robbery admission. Player transfers publish through their actual owners.
Live opening preserves known additional accounts, and Finance displays the ordered
list and selected total. Canonical dial completion supplies customer account,
statement and transfer scope under selected permissions. The
[banking contract](../content/banking.md) covers current loan actions. Saved
terminal reporting remains a separate read-only route.
Selected link preparation, linked-balance policy and terminal fact capture have
their own implemented rule/publication boundaries. The body-57 history adaptation
adds no Lua host or behavior declaration. Runtime v260 records the increased
logging host capacity. Base remains 0.1.0.

## History preservation before current selection

Read-only reinspection of Person::SetCurrentAccount 0x08163860,
FinanceInterface::ClickAccountButton 0x08068aa0, Person::Save 0x08163d60 and
Person::ChangeBalance 0x08164610 retains revision 1792877132011:770c9b27:4.
Selecting another row only stores its account-list index. Clicking the already
selected row disconnects/resets the route and dials that bank/account. Per-account
money, loan and log values are not replaced by selection.

Standalone catalog-backed log recipes are an adaptation. Body 57 gives every
Player history the same value type so a future selector can retain those recipes
and original receipt bytes without converting captions into evidence. The shared
4,096-slot limit is a standalone capacity choice, matching existing raw-bank
storage; it is not a recovered native limit. Bodies 39..56 still decode additional
Player histories as raw paired values; older current histories retain their
256-slot wire bound. Conversion runs no Lua, RNG, resource reads or rendering.

The selected/default rules and stable save references do not change. Current
selection has a private C++ candidate. Finance publishes selection and live
opening retains known additional accounts. The save format represents the histories needed by that implementation without duplicating owners.

## Private current-account selection

The native index-only transition above leaves all BankAccount values and the
starting-bank computer intact. C++ adapts that transition to its value-free
current alias by demoting/promoting owners in a private world. Body 58 retains
signed-int32 current numbers and loans, matching the existing additional values;
bodies 1..57 retain their earlier bounds and starting-bank constraint. No native
restriction to nonnegative selected keys or loan values was observed in
Person::SetCurrentAccount or FinanceInterface::ClickAccountButton.

The [selection contract](../content/financial-world.md#current-account-selection-candidates)
defines this mechanism separately from the selected link/balance rules. It runs
no Lua or RNG. New-session account initialization retains its existing bounds.
Runtime v261 records signed inputs to existing loan and account observations.
GameSession now publishes this candidate with selected security-bank descriptions.
Desktop preflights Finance, retains connection/trace/customer lifetimes, and keeps
dials/pages bound to their captured account. The security command epoch retires
older commands; the session and customer-access revisions remain unchanged.
Additional-account opening is enabled without a new Lua or save contract.

## Checks and limits

The financial-bank check covers Player raw extrema/log append, preserved preorder
and failed edits. Record vectors cover unknown/null links, a non-first current
alias, additional accounts at two banks with equal numbers, signed extrema and
paired holes/originals. They check strict new-kind fields, invalid references,
body-38 rejection, the independent current alias and the 256/257-reference bound.

Slot checks include failed publication, retry, stale state and fresh-process
inspection of the same values. The CLI reads those references under both default
and erroring replacement rules, preserving slot bytes/timestamps. Existing financial
world and transfer checks cover affected consumers. Mixed catalog/raw round trips,
legacy conversion, 4,096-slot preservation, producer authority, original-only
projection and log editing use the existing record and log contracts. Slot checks
retain additional-account recipes across fresh-process save/reselection.

Selection checks cover every captured reference, signed fields, bank/list order,
reversal after reload, maximum history, later credits and overdraft fines. An
erroring selected financial provider confirms selection invokes no gameplay rule.
Fresh probe processes inspect and resave a selection at a different bank with a
negative key/loan through both slots, retaining raw receipts, recipes and the
starting-bank role without changing files during inspection.

The [Finance check](../../tests/finance.cpp) adds live saved opening at two banks,
selected totals, non-first current selection, retained dialing/page ownership,
stale/consumed commands, a failed selected security rebind, live interest effects
and saved reopening. Active trace progress and access epoch remain unchanged.
[Earned additional-account fine payment](fines.md#earned-additional-account-payment)
now checks the actual transfer and saved confirmation UI.
[Additional-account failure](fines.md#earned-additional-account-failure) checks
saved expiry/abandonment and combined terminal money.
[Payment rule selection](fines.md#fine-payment-rule-selection-after-reload) now
checks changed confirmation outcomes with captured account histories preserved.
[Expiry/failure rule selection](fines.md#fine-expiry-and-failure-rule-selection-after-reload)
now checks active rules after reload while retaining captured fines and requests.
Account creation remains open.
Synthetic UI checks do not establish physical input or native gameplay parity.
