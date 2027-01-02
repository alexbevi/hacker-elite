# Financial world and transfers

[Content pack contracts](../CONTENT_PACKS.md)

### Financial world storage

HESESS01 body 23 requires `state.financial`. Null means financial preparation is
unknown; an object with empty banks/people is prepared empty. This domain is
independent of company, person, initialized-computer and criminal preparation.
Bodies 1..22 decode it as unknown without deriving accounts, choosing counters,
running Lua, drawing RNG or writing files. Body 23 rejects a missing key; older
bodies reject the added key. The [selected initializer](#selected-financial-world-preparation)
prepares missing facts during normal opening with an explicit new/legacy policy.

The object has exactly banks and people arrays, each bounded to 256. Each bank
has exactly host, previous_number and accounts. Host references one distinct
canonical TYPE-8 computer. previous_number is a nullable signed-32 allocation
cursor; unknown stays unknown, independently of existing accounts. accounts
retains native decimal-key tree preorder, not numeric order or the RecordBank's
sorted credential order. Duplicate numbers and invalid preorder reject.

Each account has a signed-32 number and a semantic kind:

| Kind | Other fields | Authority |
| --- | --- | --- |
| current | None. Money, person, credential or log fields are forbidden. | Must match the selected Player account's bank/number. The player-bank initialized role retains the starting bank independently. Reads use SessionAccount and the registered profile name. |
| owned | person, balance, loan, logs | person is a canonical nonzero generated-person ID. Balance/loan are signed-32 raw values, including negative values. logs owns paired raw slots. |

Every bank entry needs exactly one Password-bearing canonical record whose
Account Number equals its decimal number. Every such bank credential needs a
financial entry. Name is a separate nonempty login field and may repeat within a
TYPE-8 computer; other computers retain unique credential names. Renaming does
not reorder records or change the financial owner. Password/Security remain in
RecordBank; no second credential copy is serialized. A bank at the current
player's bank must include its current tag,
and an owned entry cannot duplicate that endpoint/number. Distinct canonical banks
can have equal account numbers. Financial banks cannot double as other initialized
services or academic/social/criminal roles. A company's public_host may reference
TYPE 8 only when that computer is a canonical financial bank; TYPE alone does not
grant that capability. Customer/admin UI and permissions remain separate mechanisms.
The [bank-record contract](../evidence/bank-records.md#name-rewrite-and-standalone-prerequisites)
establishes joint Name/Password authentication and separate first-Name account
resolution. Existing wire fields retain both keys without a new body version.

Each body-41 people entry has exactly person, current_account and accounts.
person must exist once in the population and occur once in this array. Credit
now belongs to that canonical person's nullable signed-32 ratings.credit.
[The rating contract](npc.md#canonical-non-player-ratings) defines structural
movement of retained credit_rating from bodies 23..40 without filling other facts.
accounts is an ordered array of exactly bank/number objects, bounded to 256.
Every reference resolves to an owned account belonging to that same person;
duplicates, foreign ownership and orphan owned accounts reject. A nonempty list
requires an in-range unsigned-32 current_account index. An empty list requires
null. List order is retained separately from bank preorder. Omitted people in a
prepared financial domain have no declared financial facts; decoding does not
create them. Native NPC remembered-code behavior remains separate. Additional Player-owned
accounts use the body-39 extension below.

An owned account's logs use the [shared access-log value and bank](logs.md#computer-access-log-storage).
Its account-specific JSON fields and authority are unchanged. Historical source/data
strings do not grant access or require a still-existing counterpart account. The
current player's catalog-backed purchases and raw evidence remain in the single
[current log bank](#current-account-log-storage); catalog text is not guessed into receipts. No log editing, transfer or investigation rule
is introduced by this representation.

SessionState owns this domain and includes all fields in sameWorld comparisons,
ignoring only storage generation. C++ validates it before encoding and after
decoding. Normal saves use the unchanged HESESS01 envelope/checksum, 4 MiB record
limit and two-slot publication. This representation adds no provider-state schema
or serialized locals. Known financial values survive selection changes without
initialization. Type-3 offers use these saved bank and account facts through
the [financial generation policy](mission-generation.md#financial-generation-policy).
See [native findings and checks](../evidence/financial-missions.md#financial-world-and-records).

### Current-account log storage

SessionAccount owns one SessionAccountLogBank, alongside its existing balance
and loan. Financial current tags remain value-free aliases; no financial bank
contains a second current-account log owner. Body 57 permits up to 4,096 physical
slots, matching the existing raw account-history bound. Earlier current-account
wire bodies retain their 256-slot limit. It distinguishes
visible and original values, original-only slots and empty holes. A visible entry
requires an original. Append adds a slot at the array extent, copies the original
independently and does not reuse holes. Invalid values/capacity reject without
changing the bank.

Each value is either a catalog-backed SessionAccountLog or a raw AccessLog.
Catalog values retain the existing date, unknown source, nonempty owner,
type 1, suspicious 0 and producer-authorized SessionText description. Raw values
retain a nonzero uint32 date, UTF-8 source up to 23 bytes, owner up to 127 bytes,
signed-int32 type/suspicious and three independent nullable UTF-8 fields of up to
32,768 bytes each. Empty strings differ from null. Historical counterpart names,
addresses and signed decimal amounts are raw evidence, not live references or
catalog recipes. Existing complete-record size limits still apply.

Body 50 stores each nontrivial slot as exactly visible/original, each null or a
value. Catalog values have exactly date/source/owner/type/suspicious/description;
raw values have exactly date/source/owner/type/suspicious/data, with three data
fields. Mixing description and data rejects. Identical occupied catalog copies
use the existing compact flat catalog object. That shorthand decodes to two
independent copies in the same bank. It does not introduce another log owner.
Bodies 4..49 accept only their original flat catalog shape and convert it
structurally; bodies 1..3 retain their existing empty-history conversion. Older
bodies reject pair/raw shapes. No decoding step runs Lua, looks up accounts,
formats raw evidence or writes profile/slot files. Both copies participate in
complete-world equality, checked publication and ordinary two-slot saving.

originalEvidence returns an owned original-only AccessLogBank with the same
physical extent. Raw originals remain byte-exact. Catalog originals expose
only their type-1 metadata and null raw data, so a translated purchase caption
cannot become a receipt. SessionMail uses this projection for selected fine
payment. Rendered statements use visible values, formatting catalog descriptions
at read time and raw logs through the existing action formatter. Original-only
slots do not enlarge the visible span; interior holes remain blank rows. Current
statements admit the [shared Log Deleter](logs.md#live-log-tools) under their
captured customer authority and selected Proxy permission. Its ordered edits
retain untouched recipes and independent originals; copied catalog descriptions
become raw text only in edited visible entries.

Purchases, advances and rewards append catalog-backed pairs through the same
bank. Live primary-account transfers and robbery dispatch use this same history.
Selected private [overdraft composition](#selected-player-balance-changes) is
implemented and used by software purchases, automatic/Contact advances,
deferred rewards and fine-assignment advances. Finance now publishes current-account
selection and opens known additional Player accounts through the checked owner
mechanism below.
No Lua host, feature, provider, pack version or runtime contract changes are
needed for this storage/edit adapter.
[Native mapping](../evidence/financial-missions.md#current-account-paired-storage),
[codec/wire checks](../../tests/session_record.py), [slot/restart checks](../../tests/session_storage.py),
[statement checks](../../tests/financial_customer.py), [fine confirmation](../../tests/fine_confirmation.py).

### Opening an additional bank account

Choose Create New Account at a public bank with a known number cursor and a
known Player account list. The [registration view](authentication.md#account-registration-view)
starts with blank holder, password and confirmation fields. Cancel returns to the bank menu. After creation, Continue
opens the signed-in customer menu for the new account. The Finance selection
stays on the previous account until the Player changes it there.

The selected hacker-elite:world.bank-account-opening behavior exports
register(holder, password, confirmation), which returns a boolean and has no
saved script state. Hosts provide utf8_prefix(text, bytes), holder_exists(name),
bank_cursor(), bank_has(number), random(min, max) and
accept(holder, password, number, balance, loan). The default rejects blank
fields and compares the full passwords before truncating. It truncates them
and the holder to complete UTF-8 characters within 32 bytes. It compares the
holder against the existing account owners at this bank before drawing a
number. Default allocation adds a scaled draw below 999999 and wraps as
signed 32-bit. Numeric collisions redraw from that updated cursor. The
default opens with zero balance and loan.
See the [native evidence](../evidence/financial-missions.md#opening-an-additional-account).

C++ writes the holder on the financial account and adds one security-3
credential with the decimal number in Name and Account Number. A conflicting
login name rejects before publication. The account, ordered Player reference,
credentials, link, access code, RNG and customer grant publish together after
save-size and confirmation-page checks. Decline, cancellation and stale
publication leave the world intact.

### Player account storage

Body 39 introduced the additional financial account kind player with
number, kind, balance, loan and logs. It belongs to the canonical Player
independently of the registered handle and generated-person IDs. Balance/loan are raw signed int32;
Body 57 stores logs in the same mixed catalog/raw SessionAccountLogBank as the
current account, retaining independent visible/original values and holes. The
current kind remains a
value-free alias of SessionAccount; no current money, loan or log copy is added.
Body 97 permits an optional holder on player and current entries. It records
the entered holder independently of the login record and follows the account
through Finance selection. Earlier records derive the holder from the profile
handle as before.

Optional financial.player_accounts is an ordered array of bank/number references.
Omission/null means unknown, including converted older saves. A known list contains
1..256 distinct references and includes the existing current alias exactly once;
other entries resolve to Player-owned raw accounts. Every Player-owned raw account
must occur in that list. NPC links cannot claim those values, and Player links
cannot claim NPC-owned values. Equal numbers at different banks remain distinct.
These constraints retain the current standalone mandatory-account contract; they
are integrity choices rather than new game rules.

Decoding supplies no list or default balance, runs no Lua/RNG/resource lookup and
retains list/preorder distinctions. Bodies 1..38 reject both the player kind and
player_accounts key, even null. Complete-world guards and normal two-slot saves
include every added value. Probes expose known ordered references with resolved
balance/loan, and omit unknown lists. Additional Player accounts have their own
money/log storage; current values continue to come only from SessionAccount.

Body 57 applies the [current history shape](#current-account-log-storage), bounds
and producer/text validation to every additional Player account. Bodies 39..56
accept only their existing raw paired shape and convert it structurally without
rendering text, drawing RNG or running Lua. Their valid 4,096-slot histories remain
intact. Earlier bodies reject additional Player values as before. A new mixed
history cannot be relabeled as an old raw-only body.

FinancialBank exposes separate ownedLogs and playerLogs owner lookups; current
aliases still resolve through SessionAccount. Transfer appends use raw values in
Player histories. Fine and robbery queries receive original-only projections;
statement reads and log-deletion publication retain each actual account owner.
Catalog entries expose type-1 metadata with null raw fields for receipt queries.
Editing preserves untouched recipes and original evidence, formatting only edited
visible copies. The same history is available after selecting or opening
another known Player account.

Finance lists and selects known Player accounts. The authenticated bank account
page provides [borrowing](banking.md#current-account-loan-borrowing) and
[repayment](banking.md#current-account-loan-repayment) for the current account.
Use [bank transfer](#player-bank-transfer-attempts) to move credits between
accounts. The [native bank menu evidence](../evidence/bank-menu.md#withdrawal-and-transfers)
covers the available actions. Selected link preparation and total-balance
policy are described below.
The [Player attempt](#player-bank-transfer-attempts) handles the current alias
and additional Player accounts in private settlement/admission candidates. Live
session opening preserves known additional Player accounts and their ordered
references. Pure storage/inspection and saved terminal
reporting remain available. The storage representation itself adds no Lua surface;
selected policy below uses the same body-39 values.
[Native mapping and checks](../evidence/player-financial-accounts.md).

### Current-account selection candidates

[preparePlayerAccountSelection](../../src/game/player_financial.h) validates an
explicit reference against the known ordered Player list and returns a private
world. It demotes the previous current alias into a Player-owned value and
promotes the chosen value into SessionAccount, preserving balance, loan and
mixed history exactly. Same-reference selection changes nothing. Unknown lists,
missing or NPC-owned references reject without changing the caller. Selection
runs no Lua, RNG, retail resource reads, money rule or navigation.

Body 58 permits signed-int32 current account numbers and loans and separates
the captured starting-bank role from the current alias. Bodies 1..57 retain
nonnegative current numbers/loans and their starting-bank match. Account identity
is still the existing bank/number pair, with exactly one value-free current alias;
there is no second mutable current index. Existing signed financial values are
not clamped or reinitialized when promoted. Selection and reversal preserve the
full list, credentials, cursors, histories and unrelated world state across saves.
Subsequent selected balance changes address the promoted owner.

New-session account initialization keeps its existing number/loan bounds.
GameSession::prepareCurrentAccount retains a complete captured world and returns
a checked selection command. It prepares owner promotion/demotion and selected
security descriptions against the proposed current bank. Desktop preflights Finance
before commit. Publication swaps only account/financial owners and the security
bank/descriptions, then advances the security command epoch. Connection/trace
progress, live authentication, task ownership and session revision remain intact.
Stale, consumed, cancelled or failed candidates cannot publish. Selected security
query failures retain the accepted world without running a fallback.

Finance keeps one row per saved reference and polls each balance at the existing
strict interval. Its total uses selected Player balance policy. Selecting another
row publishes the candidate without dialing or saving; clicking the current row
dials its captured bank/key. A later selection does not replace that retained
reference. Known-account dial completion establishes the canonical Name/Security
customer scope with selected permissions. Customer reads resolve the first Name
match and open pages retain that resolved account with principal/epoch guards.
See [customer navigation](authentication.md#customer-bank-pages).
Live opening now accepts known additional Player accounts. Fine offer/NPC admission restrictions remain independent.
[Interest](banking.md#l3b3b-live-loan-interest) now stages all captured Player loans,
ordered notices and one successor atomically, preserving signed wrapping,
account histories and NPC loans. [Selected APR queries](banking.md#l2a-bank-loan-terms-and-c-account-view)
already accept signed loans for current and authenticated customer pages.

### Selected Player balance changes

`hacker-elite:player.balance-change` requires player-balance-change-v1
and behaviors-v1, API 1, null state_schema, and exactly
`changed(amount: integer, balance: integer) -> nil`. The caller supplies a signed
int32 change and a producer-authorized catalog description to
preparePlayerBalanceChange. C++ applies the change to SessionAccount with int32
wrapping and appends an independent catalog-backed visible/original type-1 pair,
including for zero changes. This is the existing current account, never a debit
spread over the linked aggregate. The selected callback observes the requested
amount and the resulting balance before any fine-assignment advance.
The [stock market](authentication.md#stock-market-holdings-and-trades) queries
the linked total for buy affordability and settles the trade through this
current-account mechanism.

| Host operation | Contract |
| --- | --- |
| date() -> integer | Immutable captured game date; available only inside changed. |
| fine(amount: integer, due: integer, offence_key: string) -> nil | At most once. Amount must fit signed int32 and due must be 1..UINT32_MAX. Resolve the current bank computer and its canonical company, then run selected missions.fine and missions.fine-assignment against the private changed account. Offence receives named string arguments bank and account. |

The default requests a 500-credit fine only when the change and resulting
balance are both negative. It advances the captured date seven days and rounds
down to midnight. Overflowing dates reject. bank.overdraft.offence owns the
English notice. Replacements can suppress a fine or change its amount, due date
and offence key; the factory and assignment are independently replaceable.
Source bank/company lookup occurs only if the selected callback requests a fine.
No callback host changes money directly, touches another account or publishes UI.
The caller's original catalog description retains its producer authority.

The private result owns current money/logs, any new fine, mission ID and RNG
together. Full logs, unavailable required bank/history, exhausted IDs, child or
parent errors, cancellation and typed VM limits discard the entire candidate.
There is no default fallback. Fresh VMs share no Lua locals. The base limits are
1 MiB heap, 100000 instructions and 16 host calls; child rules keep their own
limits and typed failures. Existing body-50 logs and typed fines persist without
new save fields. This API requires a catalog description; the native null/raw
description entry point is not exposed.

This candidate does not start a daily phase or grant purchase authority.
[Software purchases](software.md#software-market-contract) compose it after
delivery preparation and publish its account, fine, mission ID and RNG effects
together. Opening preserves assigned Player fines and the selected daily phase.
[Automatic/Contact advances](missions.md#automatic-admission) compose the same
operation between assignment and grants, preserving the parent's description
authority and cancellation. [Deferred rewards](mail.md#mail-routing-and-result-candidates)
compose it synchronously at each pay call, including before later completion
consequences or money observations. [Fine-assignment advances](fines-and-investigations.md#selected-player-fine-assignment)
compose it after appending each fine; any child assignment returns its complete
world before the parent resumes. Finance now publishes current-account selection
through the checked owner mechanism above. Fine offers and NPC fines retain their gates.
[Native contract](../evidence/fines.md#player-balance-change-candidates),
[default/custom and rollback checks](../../tests/player_balance_change.py).

### Selected Player links and balance

`hacker-elite:world.player-financial` requires player-financial-v1 and
behaviors-v1, API 1, null state_schema, and exactly two exports:
`prepare(new_session: boolean) -> nil` and `balance() -> integer`.
Each query activates a fresh selected instance through ContentSet::activate.
The default and replacement use the same API; module/callback errors never fall
back to the base provider. New-session context is explicit; it is not inferred
from save generation or whether a list happens to be missing.

C++ supplies immutable observations of the captured financial graph. Available
account indices visit financial-bank vector order and then each bank's retained
preorder, filtered to the current alias and additional Player-owned values. Linked
indices visit the saved Player reference list instead. These are separate orders.
All indices are zero-based integers; negatives and out-of-range values fail.

| Host operation | Contract |
| --- | --- |
| financial_known() -> boolean | Whether the financial domain is captured. Prepared-empty differs from unknown. |
| links_known() -> boolean | Whether Player references are captured in that domain. |
| account_count() -> integer | Number of available Player-owned account references; zero when the domain is unknown or contains no declared Player bank. |
| account_bank(index: integer) -> string | Captured canonical bank address. |
| account_number(index: integer) -> integer | Raw signed-int32 account key. |
| account_balance(index: integer) -> integer | Captured raw signed-int32 balance. Current aliases resolve through SessionAccount. |
| linked_count() -> integer | Saved list length. Rejects unknown links. |
| linked_balance(index: integer) -> integer | Balance at that saved list position. Rejects unknown links. |
| linked_account(index: integer) -> integer | Available-account index for that saved reference. |
| link(index: integer) -> nil | prepare only. Append an available reference to the private replacement list. Duplicate writes fail. |

Observations continue to read the input after link writes; they never inspect a
half-built candidate. No writes leaves the original list unchanged. If writes
occur, C++ validates the complete replacement against body-39 ownership, coverage
and current-alias constraints before returning the private candidate. Money,
loans, logs, credentials, banks, RNG and all other state remain unchanged. There
is no storage, UI, connection, clock or resource host. Domain host calls at module
load fail.

The default preparation preserves known references and captures missing links
from the known available graph. Body-39 integrity means additional Player-owned
values already require a known complete list. An unknown list therefore has only
the existing current alias available, or no declared Player bank. Capturing the
alias is an explicit standalone migration policy; missing financial domains and
prepared worlds without that bank remain unknown. A replacement can refuse the
upgrade or reorder known references, while retaining complete coverage.

Balance requires known financial/link history. The default starts at zero and
adds each linked raw balance in saved order with signed-int32 wrapping. It neither
subtracts loans nor applies the obituary cap. A replacement may return a different
signed-int32 total. Unknown links, out-of-range results and provider errors reject;
there is no primary-account fallback. Link writes are forbidden during balance.
Returned totals are observations, never a second stored money owner.

The base limits are 1 MiB heap, 100000 instructions and 1024 host calls. There is
no RNG. Cancellation, limit failures, partial/duplicate writes, wrong returns and
late errors discard the private result without modifying the input. Instances do
not share Lua locals or persist provider state.

Normal opening prepares links after financial-world preparation. Saving and pure
decoding still run no rule. Known saved links survive changed providers until an
explicit selected preparation chooses to replace them. Additional-account live
opening preserves known links and actual account owners; this
query does not grant purchases, transfers or UI access.
[Canonical terminal capture](security.md#canonical-obituary-capture) now uses this
query. Supported pending fatal seizures now use the
[checked handoff](security.md#pending-seizure-execution-and-ordinary-endings).
Current save and execution identities are recorded in the
[runtime inventory](../runtime-inventory.md).
[Native mapping](../evidence/player-financial-policy.md).

### Selected financial world preparation

`hacker-elite:world.financial` uses financial-world-v2 and behaviors-v1,
API 1/Lua 5.5, null state_schema and exactly
`initialize(registered_name: string, initial: boolean) -> nil`.
Existing financial-world-v1 replacements retain that same export and their
creation hosts. They do not receive the v2 financial_record host.
[prepareFinancialWorld](../../src/game/company_world.cpp) returns a checked session
candidate. It activates the selected provider only for unknown financial facts;
known empty or populated facts skip providers, resources and RNG. Missing
preparation requires known company, population and initialized-role domains.
The caller supplies initial explicitly. The [financial opening contract](#financial-session-opening)
defines when the population is empty and records are prepared during person
creation. The initializer grants no connection, UI or account authority.

Call world once before declarations, then return explicit nil. Common company-world
resource, numeric, RNG, placement and new-object hosts retain their bounds. The
computer display recipes take the named string argument value, as in population
preparation. Existing companies, computers, people, credentials, files and player
money/logs are read-only. Company/person queries observe the captured input;
financial queries observe this invocation's declarations. Indices are zero-based
and person IDs are stable canonical references.

```text
company_count() -> integer
company_name(index: integer) -> string
person_count() -> integer
person_id(index: integer) -> integer
person_name(id: integer) -> string
current_bank() -> string
reference_current() -> nil
financial_bank(address: string, previous_number: integer) -> nil
financial_count() -> integer
financial_host(index: integer) -> string
financial_text(bank, key: string) -> string
financial_flag(bank, key: string) -> boolean
financial_previous(bank: string) -> integer
financial_has(bank: string, number: integer) -> boolean
financial_accounts(bank: string) -> integer
financial_number(bank: string, index: integer) -> integer
financial_owner(bank: string, number: integer) -> string
financial_value(bank: string, number: integer, key: string) -> integer
financial_account(bank: string, person, number: integer, password: string,
                  security, balance, loan: integer) -> nil
financial_person(person, credit, current_index: integer) -> nil
financial_record(person: integer, initial: boolean) -> nil
financial_log(bank: string, number, date: integer, source, actor: string,
              type, suspicious: integer, data1, data2, data3: string) -> nil
world_date() -> integer
date(year, month, day, hour, minute, second: integer) -> integer
advance_date(serial, days, hours, minutes: integer) -> integer
```

current_bank returns the captured PlayerBank role or empty string. reference_current
declares that bank once with a value-free current-account tag and unknown allocation
cursor. It copies no money, credentials or logs. financial_bank declares a unique
new TYPE-8 computer with a signed-32 known allocation cursor. Other initialized or
database roles cannot become banks. Bank vector order follows declarations;
financial_number visits native decimal-key account preorder, independently of
sorted login records. financial_previous rejects an unknown cursor. text keys
are company/name, flag keys are running/targetable and value keys are balance/loan.
These expose facts for Lua to filter. The default provider uses
[scaled draws](../evidence/financial-missions.md#financial-account-selection)
for the eligible bank and account positions.

The optional [company creation hosts](world.md#selected-company-generation)
also work during `world.financial` initialization. They scope mainframe and LAN
requests to companies declared in this invocation. The selected constructors
share the initializer's RNG, placement mask and resource cache. The per-person
`records.financial` provider has no computer creation hosts. Runtime v303
extends the host availability to financial initialization.

For v2 initialization, financial_record delegates one person to the separately
selected records.financial provider described below. It stages the result and
RNG in the same outer candidate. Repeated requests reject, as does requesting
generation after financial facts have already been authored for that person.
Nested resource reads share the initializer's bounded cache. A record-provider failure rejects the whole initialization;
there is no default fallback.

financial_account creates a unique signed-32 account on a new declared bank,
with owned balance/loan, canonical person reference and sorted decimal Name/
Account Number/Password/Security credentials. It appends the person's reference
and advances the bank cursor only on success. Security is nonnegative signed-32;
credit, money and loan retain signed-32 values. Each declared person requires
exactly one financial_person call. Its credit is stored on the canonical
population person, independently of account/reference ownership. This explicit
financial assignment may replace the new actor constructor's credit. current_index
is -1 for an empty list or an in-range list index. Terms may be declared before or after account creation;
complete validation rejects absent terms, orphan accounts and foreign references.

financial_log appends an independent visible/original pair to an owned account
on a new bank. The current player's account is read-only. All three data strings
are required by this initializer API, though storage separately preserves nullable
raw log fields. Existing raw-log bounds apply. Calendar/date helpers use the
30-day calendar, signed-32 components and nonzero unsigned-32 serial dates;
advance_date validates the signed offset result rather than saturating it.

The default Lua provider selects the company/password resource paths and parses
the token pools. Legacy Internal Services and bank administration password draws
retry vacant slots in the wordlist's 100-slot blocks. The default declares the
current account and seven bank companies. Custom providers can supply names from
Lua tables. Each company creates public access, Internal
Services, a mainframe, a LAN, and the public bank in that order. The default
size range of 0 through 8 yields zero access terminals. The provider then creates
one account per captured person, with credit, current selection and paired history.
All population, naming, placement, security, credentials, terms, collision retries
and history choices live in Lua. The default initializer delegates its per-person
account/history work through financial_record. Missing PlayerBank yields prepared
empty without resources or RNG. If no eligible bank or unused name is available, initialization fails.

For initial=true the default seeds history from 24 February 2010 to strictly before
24 March. Otherwise it starts at the saved world date. After each attempt, the
default advances the cursor with [scaled day, hour and minute draws](../evidence/financial-missions.md#ordinary-financial-generation).
History records the amounts in logs and leaves balances unchanged. This separate
phase uses fresh naming pools with exact existing-company exclusion and declared
bank order. It runs after people already exist. [Native evidence and deliberate adaptations](../evidence/financial-missions.md#selected-financial-preparation)
define the supported subset. Provider errors, invalid output, limits and cancellation
discard the whole candidate, including RNG, without fallback or caller mutation.

The default bank-company constructor
[initializes its stock](world.md#company-stock-initialization) after the LAN
and before generating the public bank.

### Selected per-person financial records

`hacker-elite:records.financial` requires financial-record-v1 and
behaviors-v1, API 1/Lua 5.5 and null state_schema. Its single export is
`generate(registered_name: string, person: integer, initial: boolean) -> nil`.
The default initializer and record provider share financial_world.lua. Their
public exports and replacement targets are independent; replacing an initializer
does not replace the record rule.

[prepareFinancialRecord](../../src/game/world_population.h) requires known company,
population, initialized-role and financial facts, an existing person ID and no
captured financial facts for that person. It invokes the selected generate export
once in a fresh VM. It returns a complete private session candidate and performs
no storage write, person creation, connection grant or UI publication.

Call world once and return nil. Resource, numeric, RNG and calendar hosts retain
their bounds. Financial queries observe captured banks and staged account edits.
financial_account may append accounts and sorted credentials only for the requested
person on those banks. financial_person must supply that person's terms exactly
once. financial_log may append paired history to owned accounts on captured banks,
including counterpart accounts belonging to other people. Existing credentials
and the player's current-account money/logs remain immutable. The scoped public
bank factory below is the only computer creation operation. Invalid scope,
missing terms, provider errors, limits and cancellation
discard the entire candidate and RNG without a default fallback.

A record provider with `financial-record-bank-index-v1` can use
`financial_index_host(index: integer) -> string` during full new-game population
and when the person factory creates a person or agent, including from scheduled
NPC dispatch. The host keeps captured banks in the [world name order](world.md#world-name-order).
Each computer-name occurrence resolves to its first registered address,
so same-name banks can produce repeated addresses within
`financial_count()` positions. `financial_host(index)` enumerates distinct
addresses in bank declaration order. All indices are zero-based.

The default filters that indexed bank list to running, targetable banks outside
Government before selecting the account bank or a history counterparty. It draws
the account password after the credit, cash-factor and optional loan draws. The
password draw retries vacant wordlist slots before account-number allocation. With
`financial-record-bank-birth-v1`, the provider also receives these operations:

| Host | Contract |
| --- | --- |
| `company_index(position: integer) -> integer` | Resolve a position in company-name tree preorder to an index for `company_name` or `company_type`. |
| `company_type(index: integer) -> integer` | Read the saved company type. |
| `public_bank(company: string) -> string` | Prepare one new bank at a fresh address through the selected public bank factory and advance the candidate's RNG. |

When the eligible pool is empty, the default draws from the full company index
until it finds an eligible owner. It calls `public_bank` and uses the returned
address for that selection. Later selections see the updated name index. This
includes bank births under an existing raw computer name. Account creation also
resolves the selected location's computer name. If that name points to an
earlier bank, record generation rejects the candidate. A successful birth, new
account and its history publish together. An empty eligible owner set also
rejects preparation. Date-only and independent legacy record preparation use
declaration order and reject an empty bank pool. The initial flag selects the
history start.

With `financial-record-agent-code-v1`, full new-game population and new Agent
creation copy each staged account login into that Agent's saved access codes.
The code contains the decimal account number and the saved password, keyed by
the bank's address. The existing code mechanism preserves order and handles
matching principals. This operation uses the staged account fields and leaves
RNG untouched. The code belongs to that Agent and is saved with the account.
The operation runs only during Agent creation. Runtime v385 includes the
account-name check and Agent bank codes.
[Native financial account selection](../evidence/financial-missions.md#financial-account-selection).

### Monthly membership fee

The [stateless pack event](sessions.md#stateless-pack-events) `membership-fee`
dispatches through [its Lua handler](../../packs/hacker-elite/src/game/world/membership_fee_event.lua).
The owning event registers the actor-account settlement effect. The default
handler selects `world.membership-fee` through the
[shared actor account operations](sessions.md#event-actor-account-effects),
applies each prepared effect in order, and reads its successor through the
[shared cadence operation](sessions.md#recurring-cadence).
Earlier handlers declaring `membership-fee-effects-v1` can prepare the fee
with `host.prepare_membership_fee()` and consume every effect with
`host.apply_membership_fee_effect()`. Other earlier handlers can use
`host.collect_membership_fee()` and
`host.membership_fee_deadline(date)` or the original event's `host.apply()`
and `host.next_deadline()`. These operations choose their rule through
[`world.membership-fee-compatibility`](../../packs/hacker-elite/src/game/world/membership_fee_compatibility.lua).
The stateless selector requires `membership-fee-rule-selector-v1` and exports
`select() -> nil`. It calls `host.bind(rule)` with a bare Hacker Elite
behavior ID or a qualified ID in Hacker Elite or the selector provider's pack.
The host retains one choice per dispatch for settlement and recurrence.
The bundled selector binds `world.membership-fee`. The fee behavior requires
`membership-fee-v1` and declares no provider state.
`next_deadline(date, initial) -> integer` receives the current date when seeding a missing event and the saved deadline
on recurrence. It must return a later uint32 date. The default seeds day 1 of
the following month at 01:01:01 and advances each recurrence by one 30-day
calendar month. The current date-only opening seeds from its resulting date.

`collect(actor_count) -> nil` runs when the handler requests collection. `host.rank(index)`
reads the signed Uplink rating at a one-based index. The bundled rule uses
the [shared Lua name tree](../../packs/hacker-elite/src/game/world/name_tree.lua)
to traverse the captured actors in native preorder. It sends a 300-credit notice to each
actor with a positive rating and debits the actor if `host.has_account(index)`
is true.

The bundled rule uses the [explicit actor-account debit operations](sessions.md#event-actor-account-effects).
It identifies the Player and selects the balance calculator for each NPC
charge. A debit requires a current account, a positive signed-32 fee and a
qualified plain-text receipt key. The rule has no RNG host.

With `membership-fee-notice-v1`, Lua requests one
`host.send_notice(index, identity, from, subject, body, argument, value)` per
actor. It supplies the raw sender identity, qualified catalog keys and the
body's named integer argument. The default uses the same fee for the debit
and notice and delivers the notice after any debit for that actor. The
checked inbox operation stamps the recipient and dispatch date.

Providers using only `membership-fee-v1` retain
`host.notice(index, fee, sender, subject, body)` and the combined
`host.charge(index, fee, receipt, sender, subject, body)`. Both call the
stateless [legacy charge policy](../../packs/hacker-elite/src/game/world/actor_account_legacy_charge.lua)
`world.actor-account-legacy-charge` with `run(charging, has_account) -> nil`.
The policy can stage `host.debit()` for a charge with a current account and
`host.notice(identity, argument)` for the captured recipient, keys and amount.
The default debits first when eligible, then sends the notice as Uplink
Corporation with the `fee` body argument. The host validates ownership and
accepts at most one debit and one notice for the recipient per collection.

The [actor-account settlement](sessions.md#event-actor-account-effects)
uses the selected Player balance-change and overdraft path for the Player
and the shared amount-based debit rule for NPCs.
The NPC account log stores the receipt from the
owner's default catalog in its existing raw field, before translation overlays.
A known empty account list or company mailbox receives the notice without a
debit. A selected charge for the Player before registration likewise delivers
its notice while the account is absent. Due callbacks use the actual world date
for receipts and notices. The Player notice reaches the existing mail reader,
and NPC notices enter the saved recipient queue.

For a missing fee event, the [opening schedule](mission-scheduling.md#opening-registration)
selects a stateless `seed_allowed(ratings_known, accounts_known, inboxes_known) -> boolean`
rule. The flags cover the actor cohort and each non-Player member's rating,
inbox and applicable NPC account list. A known empty account list is valid.
The bundled rule requires all three flags. A replacement may decline
seeding, and C++ rejects insertion if any required facts are unknown.
When an event is already saved, opening preserves its date and sequence
without evaluating eligibility.
By default, each due event collects separately, including events with the same
date. Each advances its own deadline and can create its own overdraft fine.
The first pending membership fee uses the reserved slot. Additional fees
use ordinary queue capacity.
Lua's debits and notices apply to the world update's private candidate.
An invalid debit or failed notice discards the entire batch, including other
staged effects. The successor, balances, receipts, fines and notices publish
together. The live scheduler identifies the event by pack and name. Opening
converts older typed rows in place to `hacker-elite:membership-fee` with an
empty payload. [Native evidence](../evidence/session-start-date.md#monthly-membership-fee).

### NPC bank transfer candidates

`hacker-elite:bank.transfer` requires bank-transfer-v1, behaviors-v1,
API 1/Lua 5.5 and null state_schema. It exports exactly:

```text
evaluate(amount: integer, financial_known: boolean,
         source_known: boolean, destination_known: boolean,
         source_balance: integer, destination_balance: integer,
         source_writable: boolean, destination_writable: boolean) -> string
```

Each request activates a fresh selected VM with no domain hosts. C++ captures
the facts; the selected rule returns transferred, refused or unsupported.
Missing account balances are transported as zero;
the known flags distinguish them from real zero balances. Writable means the
canonical representation supports balance and paired receipt writes. Owned,
additional Player and current-account aliases now all supply that mechanism.
Default Lua returns unsupported for an unknown financial domain. In a known
domain, missing accounts, amount <=0 or
source_balance <amount return refused. Otherwise writable endpoints permit a transfer. Destination balance
is available to replacement policies and does not affect the native default.

[prepareNpcBankTransfer](../../src/game/bank_transfer.h) accepts complete bank/account
references, a signed-32 amount and a canonical nonzero population PersonId as the
actor. The registered Player has no identity in this NPC request. A matching human
caption does not turn a population person into the Player. Invalid actors or worlds
fail integrity validation.

The [Player attempt](#player-bank-transfer-attempts) composes this settlement
with selected admission. The pure NPC operation does not admit Player theft;
its generation and [scheduled NPC attempt](npc.md#npc-file-attempts-and-bounce-evidence)
callers supply a canonical NPC actor. The attempt composes connection evidence,
settlement and money-transfer consequences before checked publication. A matching human
caption never acquires the actual Player identity. The separate
[session authority](#player-bank-transfer-authority) binds connected-bank,
login and Proxy facts, and [customer controls](#customer-transfer-controls)
present the Player operation.

NPC settlement returns a BankTransferResult with an owned SessionState candidate
only for transferred. Refused/unsupported outcomes have no candidate. The caller owns
publication and its enclosing world/authority guards. A returned state supplies
no access grant. This boundary changes no live session, profile or saved file.

The mechanism debits then credits with deliberate signed-32 wrapping. Aliased
source/destination references keep the balance and still append both logs. Type 6
and 7 use the captured date, source bank IP and canonical actor name on both sides.
The typed Player actor uses PLAYER, independently of the registered handle; NPCs
use their canonical person names. [Native identity evidence](../evidence/financial-missions.md#player-identity-in-transfer-receipts)
keeps this actor separate from account-owner data3. Existing stored originals are
not normalized when opening a session.
Data1 is the counterpart bank/account, data2 is the signed decimal amount and
data3 is the counterpart owner. Each append retains independent visible/original
copies at the array extent. Loans, order, allocation cursors, credit, other accounts,
queued events, date and RNG remain unchanged by settlement. Current aliases
write the existing SessionAccount balance and append raw receipts to its mixed
log bank, preserving catalog entries and paired history. They never gain copied
balance/log fields in FinancialBank. Additional Player accounts use their own
canonical money and mixed histories. Body 57 gives current and additional Player
banks the same 4,096-slot bound as raw NPC histories. Self transfers append twice
to the same owner.

All bank copies remain private until the complete candidate validates. A second
append/capacity failure, cancellation, bad provider/signature/schema/outcome or
script limit publishes nothing and has no default fallback. Script failures retain
their safe category without private payloads. Replacements may allow zero/negative
amounts or an overdraft; C++ does not repeat the default amount/funds policy.
Canonical writable targets and value bounds remain mandatory.

The operation uses existing account/log values and adds no persistent field
or VM state. Saved fingerprints remain diagnostic; current selection owns later
transfers. TraceTransfer generation composes the NPC operation; customer transfer
controls compose the Player operation through the session authority below.
[Native arithmetic and paired evidence](../evidence/financial-missions.md#settlement-arithmetic-and-original-evidence)
and the [focused check](../../tests/bank_transfer.py) cover this boundary.

### Player bank transfer attempts

[BankTransferSubmission](../../src/game/bank_transfer_submission.h) retains raw
source/destination bank/account strings and a signed-int32 amount. It is shared
with captured robbery events; the C++ name change adds no saved field or wire
conversion. Fields retain the query's 127-byte UTF-8/no-NUL bounds. Both joined
counterpart strings must also fit 127 bytes. Exact canonical decimal lookup does
not normalize padded, signed-zero, plus-prefixed or nonnumeric account keys.

preparePlayerBankTransfer accepts this submission and captures the actual Player.
Its numeric BankTransferRequest overload renders canonical keys and follows the
same path. It first composes selected bank.robbery-admission, then evaluates
selected bank.transfer against captured account facts. The optional admitted
queue is attached to the final settlement candidate after both rules succeed;
declines need no extra financial copy. Default admission may
queue an investigation before missing-account, amount or funds refusal. A
transferred result retains the admitted queue with both balances and receipts.
A refused result retains a candidate only when an event was scheduled; otherwise
it is unchanged. Unsupported discards the entire candidate, including staged
admission. That unsupported adaptation never reports an incomplete operation as
success. Late rule, capacity, cancellation and validation failures publish none
of the earlier effects.

The default uses exact Player links and the native two-minute delay. Unknown
Player-link history rejects through selected admission rather than guessing
primary-account ownership. Custom admission may avoid that read, decline or
choose another deadline. Custom settlement may change funds/amount decisions;
C++ still requires real canonical endpoints before writing values. Neither child
is replaced by a C++ fallback. Their unchanged public exports use fresh VMs.

Writable facts cover all three canonical representations. The bank.transfer
export remains the same eight-argument v1 contract; no domain hosts, state schema
or save body are added. Private preparation supports known additional accounts;
live opening retains known additional Player accounts.
Current-account log editing uses the shared selected tool; complete type-7
gameplay remains unfinished. Current execution identity is recorded in the
[runtime inventory](../runtime-inventory.md).

[Native order](../evidence/financial-missions.md#player-bank-transfer-attempts),
[owner/attempt oracle](../../tests/player_bank_transfer.py),
[authority](../../tests/bank_transfer_access.cpp),
[payment and restore checks](../../tests/lua/scenarios/bank_payment.lua).

### Selected bank robbery evidence

`hacker-elite:bank.robbery` requires bank-robbery-v1 and behaviors-v1,
with a null state_schema and exactly one stateless export:

```text
evaluate(source_bank, source_account, destination_bank, destination_account: string,
         amount: integer) -> string
```

[evaluateBankRobbery](../../src/game/bank_robbery.h) accepts two captured
BankTransferAccountKeys and a signed-int32 amount. Each bank and account field
is an independent UTF-8 string of at most 127 bytes, without NUL. Empty strings,
leading zeroes, signs, whitespace and nondecimal keys remain exact. C++ neither
parses these keys nor replaces them with canonical account numbers. The bounds
preserve the native event's captured strings; UTF-8 validation is the standalone
text boundary. The canonical financial account model remains numeric.

The caller supplies a synchronous immutable-evidence callback, scoped to those
two exact bank/account keys. The callback must resolve the captured key without
normalizing decimal equivalents. Each requested key is captured at most once per
invocation; byte-identical endpoints share one value. Evidence distinguishes
unavailable history, a known missing account and a known AccessLogBank. Known banks validate their
paired physical slots and raw metadata before use. Callback values are owned by
the invocation. Missing callbacks mean unavailable history. Source exceptions
remain errors, retain safe ScriptFailure categories and cannot become a result.

Domain hosts are available only during evaluate, after module initialization.
Side is 0 for source or 1 for destination; other values reject. Slots are physical
zero-based original-array indices, including holes. No visible-row data is exposed.

| Host | Observation |
| --- | --- |
| account_state(side: integer) -> string | unavailable, missing or known. Triggers deferred capture. |
| log_count(side: integer) -> integer | Extent of a known original bank. |
| log_exists(side, slot: integer) -> boolean | Whether that original physical slot is occupied. |
| log_type(side, slot: integer) -> integer | Signed raw type of an occupied original. |
| log_data_mask(side, slot: integer) -> integer | Bits 0..2 identify present raw fields; allocated empty strings remain present. |
| log_data(side, slot, field: integer) -> string | A present raw data field, indexed 0..2. Missing entries/fields reject. |
| contains(text, fragment: string) -> boolean | Exact byte-substring search. |

The default visits source originals first, then destination only if source did
not match. Source type 6 must contain the captured destination bank and account
as independent substrings in data1, and data2 must exactly equal the signed
amount string. Destination type 7 uses the source tokens and the same amount.
Empty captured tokens retain ordinary substring semantics and match any present data1.
A matching side returns caught without reading the other. Missing accounts and
null originals/data1/data2 do not match. Dates, log source/actor, suspicious flags,
data3, visible edits and the earlier attempt's settlement result do not participate.
Known empty/missing evidence on both sides returns clear. Required unavailable
history returns unsupported instead of inventing a clean result.

Custom providers may choose caught, clear or unsupported with different evidence
reads, including none. There is no C++ default predicate or fallback. Each query
uses a fresh selected VM, with 8 MiB heap, two million instructions and 65,536 host
calls in the default declaration. The bounds cover two complete 4,096-slot banks.
Invalid declarations, observations, host indices, outcomes, cancellation or VM
limits reject without changing the request or evidence.

This is a read-only query, separate from bank.transfer. It schedules no event,
changes no rating or money, and publishes no ending. Selected private admission
and outcome candidates are implemented below. Saved events now execute through
the [live dispatcher](#live-bank-robbery-dispatch).
Primary-account transfer writes use the [Player attempt](#player-bank-transfer-attempts); current-account log editing uses the [shared selected tool](logs.md#live-log-tools).
Raw history storage is implemented [above](#current-account-log-storage). General Player-account transfers
retain their existing gates. No save schema or persistent Lua VM is introduced.
Exact keys use the existing string export and hosts; this C++ request change
does not change the Lua runtime contract or base provider.
[Native mapping](../evidence/financial-missions.md#selected-bank-robbery-evidence),
[default oracle and replacement checks](../../tests/bank_robbery.py).

### Selected bank robbery admission

`hacker-elite:bank.robbery-admission` requires bank-robbery-admission-v1
and behaviors-v1. Its stateless export is admit() -> nil. The default uses a
fresh VM with 1 MiB heap, 100,000 instructions and 1,024 host calls.

[prepareBankRobberyAdmission](../../src/game/bank_robbery_admission.h) accepts a
captured SessionState, canonical SessionActorReference and raw BankTransferSubmission.
It returns an optional owned WorldSchedule candidate, without publication or
settlement authority. Declines return no candidate and copy no financial world. The actor must exist. Both bank/account pairs must fit the native
127-byte counterpart-text bound after joining them with one space. The existing
raw-key UTF-8/no-NUL validation also applies.

All hosts are admission-only; module initialization cannot read or mutate them.
Sides are 0 for source and 1 for destination.

| Host | Observation or operation |
| --- | --- |
| player_links_known() -> boolean | Whether the captured financial domain has a known Player link list. |
| player_account(side: integer) -> boolean | Exact joined bank/account membership in that list. The joined text must fit 63 bytes; unknown links reject. Signed linked numbers use their canonical decimal strings, without normalizing submitted keys. |
| actor_player() -> boolean | Whether the captured actor is the actual Player variant, independent of its displayed name. |
| now() -> integer | Captured session date. |
| bank(side: integer), account(side: integer) -> string | Captured raw tokens. |
| amount() -> integer | Captured signed-int32 amount. |
| schedule(date: integer) -> nil | Once at most, append a Player robbery event to a known queue at a nonzero uint32 deadline, retaining the raw request and original attempt date. |

The default checks source membership first. Only when the source is outside the
Player list does it read destination membership; only a Player destination then
requires the actual Player actor. It schedules now + 120 seconds. It does not
read account existence, funds or settlement results, so zero/negative amounts,
missing source accounts and insufficient funds do not suppress eligible attempts.
Unknown membership history fails instead of guessing primary-account ownership.
The 63-byte membership bound is checked only when that side is requested.
Standalone clock overflow rejects without wrapping a deadline.

Custom rules may decline, choose other eligibility or supply another deadline,
including a past/current date. They may avoid unavailable observations. Admitting
a non-Player actor still creates the same Player-investigation event; this API
does not add stored actor identities. These are deliberate custom differences.
There is no default retry or C++ eligibility/delay policy. Invalid hosts/dates,
repeated scheduling, queue limits, late errors, cancellation and VM limits discard
the complete candidate. Declines leave
all state unchanged. Scheduling changes only the existing queue and its cursor;
money, logs, ratings, actor state, clock and RNG stay unchanged. Accepted payloads
use [body 51](#saved-bank-robbery-events), with no new saved schema.

This private pre-settlement mechanism is composed by the
[Player attempt](#player-bank-transfer-attempts). Captured events use the
[live dispatcher](#live-bank-robbery-dispatch). Additional Player accounts are accepted by live opening. [Native mapping](../evidence/financial-missions.md#selected-bank-robbery-admission),
[default oracle and replacement checks](../../tests/bank_robbery_admission.py).

### Selected bank robbery outcomes

`hacker-elite:bank.robbery-outcome` requires bank-robbery-outcome-v1
and behaviors-v1. Its stateless export is resolve() -> nil, with default limits
of 1 MiB heap, 100,000 instructions and 1,024 host calls.

[prepareBankRobberyOutcome](../../src/game/bank_robbery_outcome.h) accepts a
captured SessionState and BankRobberyEventData. It returns an owned state plus
caught, clear or unsupported. The request uses the existing raw-key bounds and
requires a nonzero attempt date. It neither consumes a queue entry nor publishes
the candidate. All hosts are resolution-only, including reads.

| Host | Observation or operation |
| --- | --- |
| query_robbery_receipts(rule: string) -> string | Lazily evaluates a selected stateless `bank-robbery-v1` rule. The rule can belong to the outcome target's pack or its replacement provider's pack. The query captures exact canonical account originals, including the current-account adapter and additional Player accounts. |
| query() -> string | Compatibility call that selects `hacker-elite:bank.robbery`. |
| bank(side: integer), account(side: integer) -> string | Captured raw source tokens for side 0 or destination tokens for side 1. |
| amount() -> integer | Captured signed-int32 amount. |
| now(), attempt_date() -> integer | Processing date and independent original attempt date. |
| rating_delta(field: string, delta: integer) -> nil | With `robbery-rating-effects-v1`, stage a signed-int32 delta for `uplink` or `neuromancer`. |
| complete_clear() -> nil | With `robbery-rating-effects-v1`, select clear with the staged effects in call order. An empty list is valid. |
| clear(uplink: integer, neuromancer: integer) -> nil | Compatibility operation that stages both score deltas in Uplink then Neuromancer order and selects clear. |
| capture_obituary_with_date(reason_id: string, date_id: string, named_month: boolean) -> nil | With `robbery-ending-effects-v1`, stage an obituary with a producer-authorized reason key accepting date and computer string arguments. The ending rule supplies an authorized date format and chooses a named or numeric month. |
| capture_obituary(reason_id: string) -> nil | Compatibility capture using the standard long date format. |
| pause_session() -> nil | With `robbery-ending-effects-v1`, stage a pause after capturing the obituary. |
| complete_caught() -> nil | With `robbery-ending-effects-v1`, select caught after both effects. |
| caught(reason_id: string) -> nil | Compatibility operation that runs the [Lua ending flow](../../packs/hacker-elite/src/game/bank/robbery_outcome.lua) through `bank.robbery-legacy-ending` with the caller's reason key. |
| unsupported() -> nil | Select an unchanged result without child effects. |

The parent can skip receipt evaluation. Repeating a query for the same rule
returns its cached result. A different rule within the same resolution rejects
the candidate. Exactly one outcome must be selected. Each rating field may be staged once,
before `complete_clear()`. Staged effects cannot be combined with another
outcome or the compatibility operation. After successful Lua return, C++
applies each effect through the selected `world.rating-change` rule for the
Player. Each call sees the preceding candidate's ratings and notices. The
default outcome rule queries `bank.robbery` and stages Uplink +150 followed by
Neuromancer +0 when clear. Either matching receipt selects caught.

For caught, the bundled rule captures the obituary, pauses the session and
completes the result in that order. Capture resolves the source computer and
reads current facts through the selected Player balance and obituary rules.
It stamps the reason key with the outcome producer and captures the formatted
processing date and source computer name. The bundled ending rule selects
`hacker-elite:calendar.long` with a named month. The bundled reason key is
`hacker-elite:bank.robbery.disavowed.reason`. The report refreshes current
statistics and preserves existing demo/warez flags. An ending's effects may
run only once and cannot be mixed with rating changes. The queue owner handles
consumption, durable publication and terminal UI.

Known missing banks/accounts supply missing evidence; unknown financial history
supplies unavailable evidence. Account lookup compares the captured string with
the canonical decimal key exactly, so padded or otherwise noncanonical text
cannot alias a numeric account. Current catalog entries expose type-1 metadata
without rendered receipt data. Missing source computers reject only a caught
choice, matching the native fatal context requirement. Missing rating or
terminal history rejects only when that child needs it.

Custom parents can skip the query, choose different deltas or reason text, and
avoid unused history. Selected receipt/rating/balance/obituary children retain
their own replacement contracts. There is no C++ default outcome or fallback.
Missing/repeated choices, invalid hosts, late errors, cancellation and VM limits
discard the complete candidate, including staged ratings and notices. Typed
receipt-query and rating limits retain their failure category. Unsupported
preserves the entire world. Money, logs, queue, clock and RNG stay unchanged for
all outcomes. The existing body-51 codec stores the resulting ratings/notices or
frozen obituary without reevaluating rules.

This private composition grants no transfer authority. Captured events use the
[live dispatcher](#live-bank-robbery-dispatch); live opening retains known additional Player accounts. [Native mapping](../evidence/financial-missions.md#selected-bank-robbery-outcomes),
[default/custom and rollback checks](../../tests/bank_robbery_outcome.py).

### Live bank robbery dispatch

Playable opening retains pending attempts and prepares missing history without
executing outcomes. The shared queue dispatches by pack and event name.
The [stateless pack handler](sessions.md#stateless-pack-events)
`hacker-elite:events.bank-robbery` runs after queued recipient mail.
Its owning declaration registers `"event_effect": "bank-robbery"`, which
replacement handlers inherit. The effect requires the saved attempt's
canonical event identity.

With `pack-robbery-event-flow-v1` the handler calls
`host.apply_robbery_outcome(rule) -> boolean` once. The host applies the rule to
the captured transfer and attempt date. The rule must implement
`bank-robbery-outcome-v1` and belong to the event owner or selected handler's
provider pack. The default handler selects `bank.robbery-outcome` and rejects
a false result, which reports an unsupported outcome. An unavailable or
incompatible rule aborts the call.
With `pack-robbery-outcome-rule-v1`, `host.select_robbery_outcome(rule)` retains
its nil result and rejects unsupported outcomes during the call.
Older handlers can use `host.apply()` or `host.resolve_bank_robbery(payload)`.
The explicit payload must match the saved attempt exactly. Starting in runtime
v1263, both callbacks choose the rule through the stateless
[legacy outcome selector](../../packs/hacker-elite/src/game/bank/robbery_outcome_compatibility.lua).
It requires `robbery-outcome-selector-v1` and exports `select() -> nil`.
Call `host.bind(rule)` once with a bare name in Hacker Elite or a qualified
name in Hacker Elite or the selector provider's pack. The bundled selector
binds `bank.robbery-outcome`. The native binding checks that the handler
applies the outcome once and consumes its entry.
The existing scheduler detaches the due prefix, preserves equal-date insertion
order and runs at most two passes. Exact-date and future entries stay pending.

The queue remains a private scheduler value during callbacks. Clear/caught
outcomes compose into the current candidate and consume only their due entries.
Unsupported or failed outcomes reject the entire world update, preserving the
live queue, cursor, mail, ratings, RNG and other effects from earlier callbacks.
No error is converted to a consumed or successful event.

Fatal processing continues through later permitted due events. Each explicit
caught outcome captures an obituary at its own call point; a later clear event
can change ratings without rewriting that frozen report. A later caught event
captures current facts again and replaces the reason. A later unsupported event
rejects the complete candidate, including earlier terminal captures.

Nonterminal candidates use the existing complete-world stale guard and checked
security publication. Terminal candidates require GameSession::completeTerminal:
the complete world and remaining queue must save successfully before live
publication and Desktop retirement. Direct commitSecurity rejects terminal
candidates. The C++ Frontend then owns the existing timed Disavowed screen,
Return to Login and frozen-report reload. Presentation or save failure leaves
Desktop, the live world and accepted slots intact.

See [saved event payloads](#saved-bank-robbery-events) and the
[admission rule](#selected-bank-robbery-admission) for how events enter the queue.
[Native order](../evidence/financial-missions.md#live-bank-robbery-dispatch),
[dispatch/publication checks](../../tests/lua/scenarios/bank_robbery_dispatch.lua),
[terminal UI checks](../../tests/seizure_ending.cpp).

### Saved bank robbery events

Body 51 introduced typed `bank-robbery` rows with a `robbery` object. The save
reader converts those rows to stateless pack events while preserving the run
date and sequence. The packed JSON retains `source_bank`, `source_account`,
`destination_bank`, `destination_account`, `amount` and `attempt_date`.
The four strings retain the [query's raw-key bounds](#selected-bank-robbery-evidence).
amount is signed-int32, including zero and negative attempts. attempt_date is a
nonzero uint32 independent of the event's existing nonzero uint32 run date.
No ordering or two-minute relation is imposed on captured dates. Historical
missing banks, empty keys and failed settlement attempts remain representable.

The pack event carries a validated payload. The adapter reads it as
`BankRobberyEventData` with the same `BankTransferSubmission` used by the
selected query. It grants no account authority.
The historical `robbery` field is accepted only for `bank-robbery`.
Rows with agent, seizure or legal attachments are rejected. These events
share the queue's bounds, sequence cursor and equal-date insertion order.
Multiple attempts retain separate entries even when their payloads are equal.
Payloads, physical queue order and both dates participate in complete-world
comparison and normal two-slot saves.

Bodies 1..50 reject the new kind and payload. Conversion preserves old queues
without inventing attempts. Captured keys are not resolved to live accounts.
Decoding, private inspection and resaving run no Lua, initialization, clock or RNG
step. Inspection emits owned robbery_events with the complete captured payload. Current rule selection can
change while those saved facts remain intact. Invalid newest slots retain the
normal strict failure behavior.

Pure storage does not schedule attempts or execute outcomes. Selected private
admission supplies the native deadline, and the [live dispatcher](#live-bank-robbery-dispatch)
now opens and processes captured events through checked publication. General
additional Player accounts now open with their known ownership. Storage itself changes no provider,
catalog, feature or Lua runtime contract. [Native storage](../evidence/financial-missions.md#saved-bank-robbery-events),
[codec/authority checks](../../tests/session_record.cpp),
[wire, slot and reselection checks](../../tests/session_storage.py).

### Player bank transfer authority

`hacker-elite:bank.transfer-access` requires bank-transfer-access-v1,
behaviors-v1, API 1/Lua 5.5 and null state_schema. Its only export is:

```text
permits(security: integer, source_player: boolean, proxy_running: boolean) -> string
```

Each query activates a fresh selected VM without domain hosts. Security is a
nonnegative signed-32 customer level. The default returns access-denied above
10, then proxy-denied for a non-Player source while Proxy is running, otherwise
allowed. Source membership compares the exact submitted bank/account text with
canonical Player links, never the account owner's caption. Proxy running means enabled and not bypassed.
Replacements may change these decisions; invalid results, incompatible contracts,
errors, limits or cancellation reject safely without fallback. No query consumes
session RNG or changes a clock, bank, grant or saved file.

GameSession::remoteBankTransferSource reads the current numeric login's account
under selected bank.account.manage permission. This supplies the form's initial
source and grants no later write. prepareBankTransfer accepts raw
BankTransferSubmission or canonical numeric BankTransferRequest values. The
source bank must be the connected bank; raw keys reach admission unchanged. It requires
booted selected gameplay and captures the full world, session revision, access
epoch, security owner/epoch, active task registry and cancellation token. A
canonical customer grant and management permission precede transfer-access.
The submitted source number may differ from the login's number, matching the
native editable field. The selected settlement rule still owns funds decisions.

SessionBankTransfer reports Transferred, Refused, Unsupported, AccessDenied or
ProxyDenied. Transferred has a borrowed full-state candidate for presentation
preflight; Refused also has one when admission staged an investigation. Dropping a command publishes nothing. commitBankTransfer checks all
captures, active authentication/security and gameplay selection, then swaps the
current account, financial domain and world queue together. Successful money/
evidence writes and successful/refused attempt admission publish atomically;
other fields and RNG stay unchanged. Outcomes without candidates consume the
command without changing the world. A move, reset, changed world/login/security, disconnected
route, failed security owner, retired tasks, cancellation, another session or
repeated commit cannot publish through the old command. Commit does not invoke Lua.

The command composes the Player attempt above. It adds no saved field or provider
state; ordinary saves retain accepted balances, raw pairs and captured attempts,
while restoring no transient customer/transaction grant. Current selection owns
permissions and later outcomes after reload. The transfer-access export is
unchanged.
[The authority check](../../tests/bank_transfer_access.py) covers default/custom
permissions, Proxy bypass, edited source, private preflight, late/stale failures
and saved continuation under a changed permission provider with bytes/mtimes
unchanged during inspection.

### Customer transfer controls

Transfers request `bank.payment`. The account overview requests
`bank.loan-borrowing` or `bank.loan-repayment` for the corresponding
[loan form](banking.md#current-account-loan-repayment). An empty destination in
an older overview uses `bank.payment`. The [game entry](runtime.md#game-entry) selects the
[payment view](../../packs/hacker-elite/src/ui/screens/bank_transfer.lua)
(`hacker-elite:bank-transfer`) and reports `other` to the tutorial. The selected
access, settlement and credit providers decide which requests succeed.

The editor handles typing, composition and field shortcuts first. The entry
forwards control actions, maps unhandled Return and Keypad Enter to `return`
and Escape to `escape`. The view acknowledges results on `return`.

The [form](runtime.md#sheets-and-forms) receives the bank address and
eight extra arguments in order. `mode` is `transfer`, `repayment` or `borrowing`.
`phase` is `edit`, `success` or `failure`. The remaining arguments are company
name, opening cash, principal, available credit for borrowing, the amount
of a completed loan operation and the semantic outcome (empty on entry).
The [loan composer](../../packs/hacker-elite/src/ui/bank_loan_payment.lua)
chooses the quote summary, labels, editable region and result from those
facts. Loan results show the new principal.

The [editable form](runtime.md#editable-forms) requires `source`,
`destination-bank`, `destination-account` and `amount` for a transfer.
The authenticated account supplies the keyboard-only source. Escape clears
the focused field. Return inserts a newline there and does nothing without
focus. Loans require just `amount`. Both loan forms use `invalid`, `stale`
and `declined` feedback. Transfers use `invalid`, `access`, `proxy` and
`unsupported`.

The view receives
`handle(state, action, running, mode, phase, amount, destination, placeholder, source, bank)`.
The last five fields are the amount text, destination account, placeholder,
source account and destination bank. On an editable transfer the pack calls
`host.submit_transfer(source, bank, destination, amount)` with the exact
protocol prefixes and a signed 32-bit amount. A loan editor exposes
`host.submit_loan(amount)` with a positive signed 32-bit amount and an
operation fixed by the active form. Older providers may still send
`host.command("submit", decimal_amount)`.

Use `focus` with a field role. `invalid` and `placeholder` (transfer only)
take an empty argument. Cancel and result acknowledgment request `menu`
with `bank.customer-menu` and return to management on the same grant.
An empty menu destination remains supported. The default transfer result
reveals over 2000 UI milliseconds.

The selected [payment feedback view](../../packs/hacker-elite/src/ui/bank_payment_feedback.lua)
receives `handle("feedback", mode, outcome, amount, principal, candidate)`.
`outcome` describes the prepared settlement or form rejection. It is one of
`transferred`, `refused`, `unsupported`, `access-denied`, `proxy-denied`,
`repaid`, `borrowed`, `invalid-amount`, or `stale-quote`. The amount is the
submitted value (zero if parsing failed), principal is the proposed loan
principal when available, and `candidate` says whether a world preview exists.
Return `"feedback"` with exactly one command. `host.command("feedback", reason)`
uses a feedback key declared by the payment form. `host.command("result", phase)`
requires a prepared transaction and selects `success` or `failure` for
composition. The default keeps the result page for a settled or refused
transfer and for a successful loan. Form rejections and access failures
use a modal.

F5 resolves the operation again and retains the original quote, edits and
focused field. A pending command or a modal prevents replacement. Results
keep the original reveal deadline and never repeat settlement.

The [dialog host](../../src/app/dialog_form.cpp) queues one typed action
after a successful handler returns its current state. It checks the
original form and grant before execution. The [payment adapter](../../src/app/bank_payment.cpp)
checks transfer prefixes against the form and uses the registered
[session commands](../../src/game/session_command.cpp) to prepare payment.
It publishes the candidate only after the result form or modal is ready. A
provider or presentation failure discards every proposed effect, including
scheduled work. Protocol
prefixes are 23 bytes for destination bank and 15 for account keys. The
[amount parser](../../packs/hacker-elite/src/ui/bank_amount.lua) reads the
first 15 bytes of a transfer amount. A signed decimal prefix permits ASCII
whitespace, an optional sign and trailing text. Conversion failure or overflow
shows an error without settlement. Matching the placeholder in the destination
account or amount does nothing. Displayed prefixes keep UTF-8 complete.

Account strings are exact keys. Leading zeros, plus signs, whitespace, trailing
text and out-of-range numbers cannot silently resolve another signed canonical
account. The adapter builds `BankTransferSubmission` with exact raw strings,
including unresolved keys. Default settlement refuses missing targets after
admission; a replacement cannot publish a transfer to an unresolved target.
No sentinel account is invented. A protocol prefix that cuts UTF-8 remains raw
at parsing and rejects at the shared submission boundary rather than resolving
a repaired key.

Proxy/access/unsupported outcomes retain the form. Successful/refused settlement
preflights the complete result text and controls before consuming the session
command. Failed layout/provider work retains the old fields, Tab order and live
callbacks without publishing money, evidence or a queued attempt. Closed/replaced pages cancel their
token and retire callbacks/editors. Accepted money/evidence survives ordinary
save/reload; unfinished forms and commands do not. Primary-account transfers and
successful/refused robbery admission use this path. Known additional Player
accounts now open live. [Typed Player type-7 claims](mail.md#account-change-completion-mail)
now compose rewards and investigation consequences. Typed offers use ordinary
automatic/Contact admission and [default generation](mission-generation.md#account-change-generation);
[generated paid UI continuation](../evidence/account-change-missions.md#generated-paid-ui-continuation)
checks actual transfers, retries, rewards and retained investigations under
default/custom rules across saved boundaries.

The controller check covers native parsing/keyboard, default and selected access/
settlement decisions, result preflight rollback, original Player evidence and a
fresh saved continuation under changed permission with unchanged profile bytes/
mtimes. The focused Desktop customer scenario checks menu entry/cancel and renewed
same-bank navigation. Local synthetic and GOG-asset captures check layout and legibility. They do not
establish native pixel parity, physical input, audible output or native execution.

### Financial session opening

With an explicit world source, a new session can compose financial preparation
inside the selected population initializer. Both `world.population` and
`world.financial` must declare `financial-opening-v1`. The population provider
calls `open_financial_world() -> boolean` once before declaring the first
person. This host prepares the initialized computer roles and invokes the
selected financial initializer with `initial=true` and zero people. It returns
true when there are prepared banks.

When banks are present, the population provider calls
`opening_financial_record(person_id: integer) -> nil` for its latest person
before declaring the next one. This uses the selected `records.financial`
provider with `initial=true` and carries forward its RNG and account history.
The default calls it after the person's academic record. An empty financial
domain has no per-person calls. Both hosts belong to the stateless population
initializer. In other preparation paths `open_financial_world` returns false
and `opening_financial_record` rejects. The
provider export signatures and save fields are unchanged.

Providers that use the older opening contract receive the completed population
in the financial initializer after criminal preparation. That path also
prepares missing financial facts on restore with `initial=false`, so history
begins at the saved date. Known financial domains skip the initializer and its
sources and RNG. A source-free opening retains unknown facts. Decode never
creates a world phase.

During full warm-up preparation the financial initializer can call the
existing `create_internal_services(company)` host with
`internal-services-v1`. The default calls it after public access and before
its mainframe. The factory captures background files, paired logs and its
administrator in construction order. Runtime v381 extends the host to
this opening phase. [Internal Services creation](world.md#selected-internal-services-creation)

During full warm-up preparation, a financial initializer with `public-bank-v1`
can call `create_public_bank(company: string) -> string` once for each company
it declares. The default calls it after creating the other company services
and initializing stock. It runs the selected public-bank factory on the same
candidate with the current RNG. The returned address owns the empty bank,
account cursor and administration challenges. Later challenge preparation
skips the captured password. Runtime v380 adds this host to the full opening.
[Public bank factory](world.md#selected-public-bank-creation),
[native draw order](../evidence/password-administration.md#fixed-service-challenge-draw-order).

#### Opening company name pools

During a full new-game opening that will warm the world, the selected
`world.companies` and `world.financial` providers can both declare
`opening-company-name-pools-v1`. The ordinary company initializer calls
`capture_company_naming_pools(prefixes: string, suffixes: string) -> nil`
once after completing its draws. Both arguments contain ordered,
newline-separated tokens. Each string is at most 65,536 bytes and contains
no NUL. The prefix list may be empty, which lets the bank initializer reload
it on its next draw. The suffix list must contain tokens.

The selected bank initializer can then read either list with
`opening_company_naming_pool(kind: string) -> string`. The keys are
`prefixes` and `suffixes`. The host transports temporary data between
the two private candidates. Both scripts own their draws and the lists
are absent from saved state. Date-only
and legacy opening keep their separate financial name pools.

The ordinary and bank phases use scaled prefix and suffix draws for each
discarded and kept name. Each draw pair removes the selected prefix and leaves
the suffix available. The bank phase reloads the prefix list when
depleted. Warm-up keeps a repeated retained name and consumes the
native pairs of draws. The later bank company gets its own key,
derived from its Public Access address, and keeps the repeated native
name for display and name-based rules. The named Internal Services,
mainframe and LAN factories use the first company's size. The new bank
company owns its stock, service addresses and mailbox actor. Date-only
and legacy opening keep their existing unused-name selection.
[Native bank replay](../evidence/session-start-date.md#linux-opening-through-the-bank-companies)

The default creates seven bank companies before generating its 50 people and
30 agents, with eight financial banks including the existing Player bank.
Full [Player registration](sessions.md#opening-player-registration) seeds an
empty Player bank in this phase and allocates the account after warm-up.
Bank-company internal servers participate in supported target selection. The
earlier bank phase and interleaved financial history change the RNG used for
new people and offers. Existing saves keep their recorded offers and RNG.
Customer account views use the authenticated read contract above. Initial/live
Balance/Loan offers use the selected generator. Known additional accounts open live; complete type-7 gameplay remains unavailable.

Preparation and restored publication perform no implicit storage write. First
new-world publication saves the complete candidate once. A first-save failure
retains the prepared financial world for retry without another Lua run. A later
provider/source failure discards the whole opening. Explicit saves persist the new
phase using the existing body-23 contract. Restore starts disconnected with no
transient tasks or account grant. Active provider selection owns later rules, while
known saved banks, money, credentials, history and RNG retain their canonical values.
The [opening check](../../tests/financial_opening.py) covers default and custom
early banks, older and empty providers, failures after nested record preparation,
first-save retry, and fresh-process restore under a changed provider.
