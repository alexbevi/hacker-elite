# Financial accounts and missions

## Scope and reference

This recovery establishes the dependencies for ordinary type-3 balance, loan and
transfer-tracing jobs. Selected missing-world preparation implements the supported
bank/account/history subset below, ordinary Balance/Loan generation and deferred
claims, including generated TraceTransfer objectives and atomic transfer effects.
Default/custom paid trace-job and recurring save/reload/UI acceptance use the
[financial journey](#default-paid-financial-journey).
Type-7 account-change generation, completion and required investigations are
[recovered separately](account-change-missions.md); their read-only query and typed
objective persistence and scoped NPC-account transfer controls are implemented.
Typed type-7 claims now compose completion and investigations through
[deferred mail](account-change-missions.md#deferred-player-claims). Stored typed
offers now use ordinary automatic/Contact admission and
[default generation](account-change-missions.md#selected-ordinary-generation).
[Generated paid UI continuation](account-change-missions.md#generated-paid-ui-continuation)
now covers default/custom account-change jobs, actual transfers, retries, rewards
and saved investigations. General
Player transfer/robbery admission, account creation/closure UI,
loan mutations and bank administration remain separate implementation work.

Read-only MCP project, metadata, Program Information, analysis and function calls
identify `/Users/alex/Uplink.gpr`, exact open `/Linux/uplink.bin.x86`,
`x86:LE:32:default`, gcc, base `0x08048000`, 6710 functions, analyzed and idle.
The imported SHA-256 is
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Function responses retain revision `1792877132011:770c9b27:4`, unsaved false.
Manager status/instances identify ready PID 9614 at port 8089. Doctor retains its
basename/full-path mismatch; exact MCP identity checks establish the responding
program separately. No annotations, binary changes or native execution occurred.

## Canonical bank and account facts

| Qualified Linux function | Address | Observed contract |
| --- | --- | --- |
| WorldGenerator::GenerateRandomWorld | `0x0815abb0` | Creates 30 ordinary companies, seven bank companies, 50 people and 30 agents before 20 mission attempts. This is native order, not the standalone opening order. |
| WorldGenerator::GenerateCompany_Bank | `0x0815a9a0` | Uses GenerateBankName and GenerateCompany with company type 3, size from normal 4/4, growth 10/20 and alignment 0/50, then creates its public bank server. Size/growth have binary32 stores before integer conversion. |
| WorldGenerator::GenerateCompany | `0x0815a770` | Creates company facts, public/internal servers, central mainframe, LAN and size/20 extra computers, an employer Person at the public server and Grow(0). Bank companies use this factory before adding their bank server. |
| NameGenerator::GenerateBankName | `0x081409b0` | Delegates to GenerateCompanyName. Bank names therefore use the company token mechanism, not a separate fixed list of bank captions. |
| NameGenerator::GenerateCompanyName | `0x08140830` | Uses the shared A/B token pools, draws A then B, composes the bounded 64-byte name and removes A while retaining B. A saved list of kept names cannot reconstruct previously discarded A tokens. |
| WorldGenerator::GeneratePublicBankServer | `0x08157500` | Creates BankComputer, TYPE 8, company-owned International Bank name, generated location, trace speed 5/action 9 and ordered level-5 Proxy/Monitor. Customer UserID difficulty is 100. The initialized Uplink bank uses this factory but is separately marked not targetable. |
| BankComputer::BankComputer | `0x081096f0` | Constructs the ordinary computer and an account tree, then seeds PreviousAccountNumber with R(999999). |
| BankComputer::GenerateUniqueAccountNumber | `0x081091b0` | Adds R(999999) to the saved counter; formats its decimal key and repeats only on collision. It does not select an unused vector index. |
| BankComputer::Save / Load | `0x08108f80`, `0x08108ff0` | Persist the base computer, PreviousAccountNumber and account tree. The allocation cursor is not reconstructed from account count. |
| BankComputer::CreateBankAccount | `0x08109500`, `0x08109300` | Creates an owned financial account and a distinct login record. Record Name and Account Number are the decimal account number; Password and Security come from the account. Inserts the record sorted by Name. Account zero warns rather than asserting. |
| Person::CreateNewAccount | `0x08164460` | Creates security-3 account with balance cash+loan and the supplied loan, then appends the bank/account reference to that person's ordered account list. |
| Agent::CreateNewAccount | `0x08101950` | Calls Person creation, then remembers the generated account/password code on that agent. This is not a grant to the player. |
| BankAccount::GetAccount | `0x08108230` | Resolves a real VLocation/BankComputer and exact account-tree key; missing location, wrong class or missing key returns null. |
| RecordGenerator::GetFinancial | `0x08152550` | Resolves the person and their first account-list entry, then resolves that real account. Missing person/list entry/account asserts. |
| Person::Save / Load | `0x08163d60`, `0x08163f10` | Persist the current-account index at +0x100 and ordered account references at +0xec. Rating::Save `0x081668f0` retains signed credit rating at Rating+0x94. GetFinancial explicitly reads list entry zero, independently of current selection. |
| BankAccount::Save / Load | `0x08107af0`, `0x08107bf0` | Persist owner, password, security, number, signed balance, loan and the owned LogBank. Native save import is outside the standalone contract. |

Financial account owner is a person's name. The login principal is its decimal
account number. Neither is a company caption. Account credentials and balances
must refer to the same account without copying its balance into RecordBank fields.
BankAccount::SetBalance `0x08107980` stores the two supplied signed values
without clamping.

#### Scaled account-number draws

The pinned Linux x86 bank constructor at `0x081096f0` and allocator at
`0x081091b0` both call `NumberGenerator::RandomNumber(int)` at
`0x08143e80` with bound 999999. The constructor stores one draw. The allocator
adds a draw to the existing cursor, keeps the signed 32-bit result and
looks up its decimal key. On a collision it adds a new draw to the
resulting cursor. The account constructor at `0x08109500` allocates the
number before publishing the account and login record.

Default Lua uses the [Linux bounded conversion](session-start-date.md#bounded-draw-arithmetic-across-builds)
on the portable stream when it seeds a bank or allocates an account.
This covers the Player's opening registration, generated people and
agents, and public account opening. The non-deferred bootstrap combines
its constructor and registration draws as before. Saved banks supply the
captured cursor and accounts. A private candidate publishes the cursor,
account, decimal login, references and RNG together.

#### Native bank company naming

In Linux x86 revision `1792877132011:57ded7a6:3`, ordinary
`WorldGenerator::GenerateCompany` `0x0815aab0` and bank
`GenerateCompany_Bank` `0x0815a9a0` each call the name generator once for
the length check and again for the kept name. Disassembly at `0x0815a9a7`
and `0x0815a9f3` confirms both bank calls. `GenerateBankName`
`0x081409b0` uses the same `GenerateCompanyName` `0x08140830` and
global token lists as the ordinary phase. GenerateCompanyName calls the scaled
selector for the prefix at `0x0814085d` and the suffix at `0x08140867`. The
native company cohort uses
60 prefix draws before the first bank company draws from the remaining
prefixes. Both phases retain the suffix pool. `LoadNames` `0x0813ff40`
loads a pool when empty. Its list insertion at `0x08055eb0` appends the
tokens in resource order. No startup call resets the company pools between
the 30 ordinary and seven bank constructors at `0x0815abb0`.

The standalone full warm-up passes the remaining ordered lists from the
selected ordinary provider to the selected bank provider. It retains the
drawn name on the common path. A duplicate kept name uses the existing
unused-name selection to retain unique standalone company references.
The financial opening check supplies four carried prefixes and a distinct
suffix. It checks that the first two bank companies use the carried
prefixes and that all seven retain the suffix after the prefix refill.
[Opening company name pools](../content/financial-world.md#opening-company-name-pools)

#### Financial account selection

The GOG Linux x86 program `uplink.bin.x86` (SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`)
uses NumberGenerator::RandomNumber(bound) `0x08143e80` for each bank,
fallback company and account slot. The default Lua rules map one 31-bit
draw to the slot with `(raw * bound) >> 31`. Selecting from a singleton
still consumes a draw. Selecting an account from an empty bank consumes
none. An ineligible company drawn during fallback consumes a draw before
the next attempt.

GenerateRecord_Financial `0x08152980` selects a bank at account birth
and selects a bank and account for each history transfer attempt.
Generate_FindData_FinancialRecord `0x0813a8b0` selects the source account
before the subtype and selects a destination bank and account for a
transfer trace. Generate_ChangeAccount `0x081335f0` selects both accounts
before the null and Player owner checks. Generate_PayFine `0x08135b10`
selects a bank and then an account. The standalone fine provider requires
a captured eligible bank with accounts. Save It for the Jury calls the
same bank selector after resolving the person's home.
[Jury assignment](ordinary-missions.md#arc-jury-assignment)

In `org.hackerelite.base`, the callers are `records.financial`,
`missions.generate`, `missions.fine` and `world.plot-scene`. They apply
the scaled slot before calling the existing account or computer hosts.

Random account selection has a different order from login records.
BankComputer::GetRandomAccount `0x08109090` converts its account tree to an array,
returns null without a draw when empty, otherwise draws R(size), including a
singleton. BTree<BankAccount*>::RecursiveConvertToDArray `0x08062c80` visits the
current node, then its left and right subtrees. It is preorder, not sorted account
number order. RecordBank::AddRecordSorted `0x0811c820` instead inserts before the
first lexically greater Name. A storage design must retain both observations;
sorting accounts numerically or using login-record order changes native choices.
BTree<BankAccount*>::PutData `0x081098e0` compares decimal keys with strcmp,
descending left for less-or-equal and right for greater. CreateBankAccount's
earlier duplicate guard makes the financial account keys unique.

The macOS 1.6.9 selector at `0x1000d8de0` uses the account tree rooted at
BankComputer `+0x278`. Its converter at `0x100018280` visits the left
subtree before the account and the right subtree after it. The resulting
pool is in decimal-string key order. The save converter at `0x10000f540`
also uses that order. On load, insertion at `0x10000b600` rebalances the
tree through `0x10000fc00`. Ghidra revision `1792887617858:aebc3458:3`.
The [reopened ledger comparison](session-start-date.md#reopened-bank-histories-after-the-two-pass-replay)
checks the macOS selector at 44 positions. The standalone default uses
the GOG Linux preorder above. The macOS replay orders the projected
selection pool by key while retaining standalone storage order.

WorldGenerator::GetRandomComputer `0x0815a0d0` filters its native computer-index
traversal by TYPE bitmask, targetable and running, excluding Government owners.
It draws from the resulting order. `World::CreateComputer(Computer*)` `0x08170b00`
inserts a generated bank using its raw computer name. The converter
`0x081628c0` visits each name before its left and right subtrees through
`0x08162840`. `GenerateRecord_Financial` `0x08152980` uses this selector
at account birth and again when choosing the other bank for a history entry.
In the pinned Linux x86 revision `1792877132011:57ded7a6:3`, an empty result
calls `GetRandomCompany` `0x08154c80`. It draws positions in the complete
company-name index and rejects ineligible owners. `GenerateComputer` `0x0815a050`
dispatches mask 8 to `GeneratePublicBankServer` `0x08157500` and returns the
born bank directly. Later selectors resolve each raw name through
`World::GetComputer` `0x081706a0`, including names shared by two bank addresses.
`Person::CreateNewAccount` `0x08164460` looks up the chosen VLocation by
address and resolves its computer by the name `World::CreateComputer`
`0x08170b00` saved via `VLocation::SetComputer` `0x0816fdc0`. If an older bank shares the name, native
account creation writes to that bank. The new-bank lookup inside
`GenerateRecord_Financial` then asserts because the account is missing from the
returned new bank. Standalone rejects the indexed record candidate before the
wrong-bank write. A factory or mission can still store separate banks under
the same raw name.

For full new games and live person or agent births, the selected record provider
receives the preorder of captured bank computers. The adapter derives the order
from the raw names and insertion order of the entire captured computer index.
The default uses it for both account
creation and history counterparty draws after applying the existing
running, targetable and owner filters. The opening regression checks the
published accounts against an independent recursive partition of the computer
insertion list. Its fixture distinguishes declaration order, sorted names and
preorder. The [person factory vectors](../../tests/person_factory.py) compare
bank choice, account number and final RNG for later ordinary and agent births,
including account creation with an empty eligible pool. The checks reopen a new
bank, use it in the next birth, and verify rollback for a factory failure or a
same-name conflict during account creation.
[Selected per-person financial records](../content/financial-world.md#selected-per-person-financial-records)

`Agent::CreateNewAccount` `0x08101950` calls the Person constructor and passes
the returned number and supplied password to `Computer::GenerateAccessCode`
`0x08109b30`. It calls `Agent::GiveCode` `0x08101540` with that result and the
bank address. GiveCode ignores an exact duplicate and replaces an existing
code for the same parsed principal at the same address. It does not grant a
link or draw RNG. Ordinary `Person::CreateNewAccount` only creates and records
the account. The [startup check](../../tests/session_startup.cpp) compares
private bank codes and account logins in the first saved world, and the [person
factory check](../../tests/person_factory.cpp) covers later Agent births.

## Selected financial preparation

[The public preparation contract](../content/financial-world.md#selected-financial-world-preparation)
maps the recovered rules to `org.hackerelite.base:world.financial`,
`financial-world-v2` and stateless `initialize(string, boolean) -> nil`.
The initializer's export shape remains compatible with financial-world-v1 custom
providers. V2 adds candidate-only delegation to the selected
`org.hackerelite.base:records.financial` generate export under financial-record-v1.
Both default behaviors share financial_world.lua; the account/history algorithm
has one Lua implementation. Each record invocation uses a fresh bounded VM and
the outer initializer shares its resource cache with delegated work.
[Lua](../../packs/hacker-elite/src/financial_world.lua) owns company
names/token paths, cohort counts/order, placement, security, passwords, allocation
draws/collisions, credit, cash/loan and seeded history. [C++](../../src/game/company_world.cpp)
supplies candidate-only operations and validates complete canonical references.
The eleven existing numeric hosts preserve explicit binary80/binary32 operations;
no arithmetic or RNG algorithm was added to the VM.
The per-person C++ entry requires existing uncaptured person and bank facts. It
permits scoped account, credential, history and RNG changes. Indexed record
providers can also request a bank birth through the selected bank factory.
GenerateRecords at 0x081549f0 calls the same financial generator
at 0x08152980 after Social, Criminal and Academic generation. That function uses
the current World date for history and does not use its age argument. This
reusable legacy entry retains declaration order and the initial-history
adaptation below.
The Lua normal helper computes each binary32 running sum plus the 31-bit random
fraction exactly in binary64, then performs the recovered binary32 store. That
sum needs at most 35 significant bits. Final scaling/clamping remains extended.
Constants and unchanged history mean/variation are reused within the invocation
to fit the existing numeric scratch bound for the supported cohort.

The supported bank-company factory creates public/type-1, internal/type-2,
mainframe/type-4, LAN/type-0x40 and bank/type-8 computers in that order.
`GenerateCompany_Bank` `0x0815a9a0` returns from `GenerateCompany` before calling
`GeneratePublicBankServer` `0x08157500`. The normal size draw is bounded by 0
and 8, so the shared size/20 loop creates zero access terminals. The standalone
initializer uses the selected mainframe and LAN factories between Internal
Services and the bank's placement. Their hosts and RNG advance the same
candidate, affecting later bank placement and account draws. Employer Persons
and stock use the [company birth contract](ordinary-missions.md#ordinary-company-lan-population). The
legacy Internal Services draw and both words in the legacy public bank's
complex-password draw retry vacant slots, following the
[constructor evidence](password-administration.md#company-and-lan-password-draws).
The existing initialized current account is referenced without changing its money,
credentials, logs or unknown allocation cursor. Each captured person receives one
owned account, an ordered reference, current index zero and credit facts.

This separate phase has explicit standalone adaptations:

- Fresh Lua name pools exclude exact existing company names. Native uses shared
  continuation pools; the saved kept names cannot recover discarded A tokens.
  The provider retains discarded/kept name draws, pool removal/reload and bounded
  composition within its supported phase. Exhausted names fail without retries
  that fabricate another pool. Custom providers can choose paths or Lua lists.
- In this independent preparation phase, eligible bank order is declaration
  order. Account selection within each bank retains native decimal-key
  preorder. An empty eligible pool fails.
- The explicit initial flag selects 24 February 2010 for prehistory; otherwise
  history begins at the captured saved date. This allows fresh-world prehistory
  despite the standalone's later phase and avoids backdating legacy saves. Logs
  stop strictly before 24 March, do not transfer money, and retain the initiating
  person's data3 on both sides. Native all-zero date steps remain possible within
  the selected invocation budget.

The [financial opening contract](../content/financial-world.md#financial-session-opening)
now supports bank creation before person generation. In the pinned Linux x86
program at revision `1792877132011:57ded7a6:3`, `GenerateRandomWorld`
`0x0815abb0` runs seven bank companies before the people and agent loops.
`GeneratePerson` `0x08156cc0` and `GenerateAgent` `0x08156780` both call
`GenerateRecords` `0x081549f0` after inserting their person. The record generator
calls social, criminal, academic and financial in sequence before the next birth.
The standalone starts each person's financial record after academic preparation
and before the next birth. The [selected record opening](../content/records.md#new-session-record-opening)
prepares social and criminal records earlier in the same person sequence.
See the [full startup sequence](session-start-date.md#native-world-warm-up)
for remaining opening and RNG differences.

[The preparation check](../../tests/financial_world.py) uses an independent exact
rational normal/store implementation and pointer trees to compare complete
supported company/computer/account/credential/history results and final RNG.
It separately exercises custom literal names/terms/current selection, resource
paths, failures, cancellation, the 80-person cohort and fresh-process known/empty
restoration under an erroring replacement. Storage bytes/mtimes are read-only on
restart. This is synthetic macOS contract coverage, not retail gameplay or UI parity.

[Opening integration](../../tests/financial_opening.py) checks the supported
cohort, existing Player money, custom early bank and per-person record callbacks,
explicit legacy history policy, first-save retry and late-provider failure.
Fresh-process opening uses an erroring replacement and forbidden sources to
verify known populated and empty worlds retain their records without writes.
Frontend startup and default/custom ordinary paid UI journeys pass with the enlarged
world and changed initial offers. Fresh-process journeys compare the complete
saved canonical record, including financial facts, then exercise recurring offers
without rewriting the profile. These are local synthetic macOS checks; customer
account UI, retail execution and native gameplay parity remain unverified.

## Opening an additional account

The pinned Linux program /Linux/uplink.bin.x86 at revision
1792877132011:57ded7a6:3 provides the following static observations.

| Function | Address | Observed contract |
| --- | --- | --- |
| WorldGenerator::GeneratePublicBankServer | 0x08157500 | Public Create opens page 4. Cancel returns to the public menu. Script 11 submits the three fields, then page 5 acknowledges creation and opens the account overview. |
| Script11 | 0x08062070 | Checks the holder, password and unmodified placeholder values. Compares confirmation before truncating the holder and password to 32 bytes. Checks exact raw holder names in this bank's account tree. On success it calls the Player with zero balance and loan, adds the bank link and sets numeric customer identity. |
| Agent::CreateNewAccount and Person::CreateNewAccount | 0x08101950 and 0x08164460 | The Person passes security 3 and balance plus loan to the bank, then appends the bank/number reference. Agent remembers the number/password access code. |
| BankComputer::GenerateUniqueAccountNumber | 0x081091b0 | Adds a draw in 0..999998 to the previous signed 32-bit cursor and tries again from the updated cursor on a numeric collision. |
| BankComputer::CreateBankAccount | 0x08109500 and 0x08109300 | Creates the holder and financial account, then inserts a separate sorted Name/Password/Security/Account Number record using the decimal number as Name. |

The [standalone contract](../content/financial-world.md#opening-an-additional-bank-account)
uses a blank form and the existing customer menu. The stored holder is independent
of the login name and follows the canonical Player account through Finance.

## Bank account closure

The Linux x86 public bank constructor `WorldGenerator::GeneratePublicBankServer`
at `0x08157500` and its macOS x86-64 counterpart at `0x1001367c0` construct
a confirmation dialog at page 19 and an acknowledgment at page 20. Neither
constructor routes its customer menu to the dialog. Cancel targets customer
page 3, Close invokes script 13, and the acknowledgment's OK targets public
page 0.

`ScriptLibrary::Script13` at `0x08061b40` on Linux and `0x100013510` on
macOS resolve the account from the signed-in record's account number. They
reject a nonzero balance before checking for a nonzero loan. When both are
zero, they call the close routine and reset the remote identity to Guest,
security level 10. The script targets page 3 on both refusal and the
zero-balance path.

Disassembly of `BankComputer::CloseAccount` at `0x08109140` on Linux and
`0x1000d8d90` on macOS shows stack-local account number formatting and a
return on the normal path. It performs no account or credential removal and
no Finance selection update. The Linux and macOS binary SHA-256 digests
are, respectively,
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d` and
`05d9fbee1da9aa4690354ceee20fc9c1d1df7a5103dab9568be6a7931994386c`.
The Ghidra revisions were `1792877132011:0c9fe5fc:47` and
`1792887617858:aebc3458:3`, respectively.

## Customer account access

Fresh reads of the same pinned Linux program and saved revision establish the
customer path. These are native control/data-flow observations, not native execution.

| Qualified Linux function | Address | Observed contract |
| --- | --- | --- |
| WorldGenerator::GeneratePublicBankServer | `0x08157500` | Public page 0 has About/Create/Manage/Admin destinations 1/4/2/6, all threshold 10. Customer UserID page 2 has difficulty 100 and next page 3. Management page 3 has View Account/View Statement/Transfer/Loans/Done destinations 12/11/7/10/0, all threshold 10. |
| UserIDScreenInterface::ProceedClick | `0x080b75b0` | Require a connected player, truncate name/code to 127/63 bytes and query the actual computer RecordBank. Invalid credentials reveal the existing error without navigation. Success installs the entered customer name and matched record Security, plays login.wav, appends a computer login log and runs the configured next page. Exact admin starts a trace; ordinary numeric customer names do not take that login branch. Password-target Monitor tracing remains separate. |
| MenuScreenInterface::Create | `0x080a4830` | Dim an option with no callbacks when the current security is greater than its threshold. Equality is permitted. Enabled icon/text rows use the recovered three images and callbacks. Management's five movements use successive 200 ms durations. |
| MenuScreenInterface::ClickMenuScreenOption | `0x080a5060` | Resolve the endpoint from the control's stable identity and run its declared next page unless -1. Captions are not routing identities. |
| AccountScreenInterface::Create | `0x0808a4a0` | Require BankComputer object ID 0x1b, resolve the current remote Name to a login record, read Account Number and look up that bank's exact decimal tree key. Missing record/field clears the retained account and returns without building the page. A null tree account has Unknown identity placeholders. It does not fall back to the player's selected account or search financial owners. |
| AccountScreenInterface::Update | `0x0808a0a0` | Observe the retained account's signed balance/loan and APR thresholds with strict wall-clock >5-second polling. No money mutation occurs. Creation displays owner/number immediately and invokes Update; the existing C++ view retains its explicit first-poll adaptation. |
| AccountScreenInterface::CloseClick / EscapeKeyPressed | `0x0808ab00`, `0x0808ab70` | Follow the configured next page 3 on the same connected bank. Escape calls the close path. |
| UserIDScreenInterface::Remove / AccountScreenInterface::Remove | `0x080b6840`, `0x0808a3f0` | Retire the page's own controls, including its known-code rows or account fields. |
| RemoteInterface::RunScreen / RunNewLocation | `0x080ae120`, `0x080aed20` | Screen replacement rejects another computer, retires the old page and creates the chosen page without resetting security. New-location replacement resets Guest/10 before creating the destination. Thus management/account/public navigation within the same bank differs from disconnect/reconnect. |

[The permission/read contract](../content/authentication.md#customer-bank-account-authority)
maps threshold policy to selected world.authentication, feature
world-authentication-v10 and operations bank.account.read/manage and
bank.statement.read. Lua owns whether a security level can read or navigate;
C++ owns current scope, record/account binding, canonical financial-bank integrity
and owned read values. The English catalog owns the native Log in subtitle.

The canonical financial schema requires each password record's Account Number
to reference one unique existing financial account. Its login Name may differ
and repeat. The [record browser recovery](bank-records.md#name-rewrite-and-standalone-prerequisites)
establishes the joint Name/Password query and separate first-Name account lookup.
Unknown/malformed records do not fabricate a standalone account or silently
select the Player's current one. The query returns no result for unknown/empty
financial facts, a missing account record, partial/stale authority or denial.
[Login evidence](../content/logs.md#selected-access-log-writes) publishes separately
with authentication. The [customer pages](../content/authentication.md#customer-bank-pages)
connect public entry, UserID, management and account overview. Bank Records,
[account opening](#opening-an-additional-account), closure and loan operations
have separate entry paths.

[The focused access check](../../tests/financial_access.py) exercises canonical
numeric and renamed credentials, duplicate-Name query order, inclusive default
threshold 10, custom permission overrides,
equal account numbers at two banks, copied/current money reads without Finance
retargeting, unknown/empty financial facts, foreign principals, stale credentials/
routes, provider failure and fresh-process restore under a denying replacement.
Read-only saved bytes/mtimes and complete record preservation are checked separately
from transient reauthentication. This does not establish customer UI or gameplay parity.

### Customer page integration

Desktop resolves financial banks by their canonical declaration, including selected
Lua endpoints and names. Manage opens the existing UserID form; the existing password
task targets its stored account Name and selected credential. A public connection
or discovered password supplies no account grant. Login preflights the management
menu and selected read/manage permissions before publishing authentication.

The [shared menu widget](../../packs/hacker-elite/src/ui/widgets/menu.lua)
uses alpha .85 and normal hover/click variants for enabled icons. Denied
rows use alpha .5, dimmed text and no callbacks.
The default permits all five management destinations through security 10. Read is
separately required for View Account, so a custom denial need not disable Done.
This separation is the authoring API's deliberate adaptation of the native uniform
threshold. Statement rows additionally require selected statement-read permission.
The customer Transfer row opens the transfer form. Loans gives unavailable feedback.

The menu and account page capture session revision, endpoint, access epoch and full
principal. Account reads/polls resolve that principal's canonical account and selected
APR without retargeting Finance. The existing strict wall-clock interval is retained.
Account OK returns to management; Done returns to public page 0 without resetting
the connection or authentication. Retired pages/callbacks cannot act after disconnect.
Destination text/image preparation precedes source retirement, so view failure retains
UserID or the menu. Authentication-provider failures still revoke their authority.

[The customer UI check](../../tests/financial_customer.py) exercises these supported
paths with synthetic SDL events and assets. Its custom world changes bank/company
names, endpoint, credentials and account values. Separate selected permission cases
deny Read, deny all rows at native security 11, or allow that level. Failure cases
make menu/account text unrenderable to check preflight preservation. Default/custom
fresh-process inspection starts disconnected, requires login and compares complete
saved records, permitting only the checked connection/login/disconnect computer-log
appends. Profile bytes/mtimes remain unchanged. Its two-person world selects a no-offer
rule because it does not populate all banks for ordinary mission generation.
Pixel review covers the account
view and enabled/disabled menu rows. These checks do not execute the retail binary
or establish physical-input, audio or full native gameplay parity.

### Read-only statement presentation

LogScreenPage shares its fifteen-row native layout, span/scroll logic and action
formatter between computer logs and customer statements. A BankStatement source
captures the exact FinancialAccountReference. Live reads must retain that reference,
connection, epoch and full principal. Close/Escape returns to the authenticated
customer menu on the same bank. Menu and row preparation precede source retirement;
a failed statement entry keeps the prior menu, authority and world.

Owned accounts supply sparse AccessLogBank values. Current accounts retain their
existing SessionAccountLog vectors; only visible rows resolve the producer's
catalog recipe as data1 before applying the shared From wrapper. No raw bank or
original is invented for current recipes. Transfer rows preserve raw amounts,
use the bounded counterpart tokens and omit data3 receiver names. The subtitle
is org.hackerelite.base:remote.logs.statement.subtitle; company titles come from
the canonical bank, independently of the connected computer's name.

Descriptions use a single clipped line. Native LogDraw passes the complete
description to GciDrawText at x+100/y+10 inside the 400x14 row scissor.
GciDrawText at `0x08174420` forwards to `0x081742c0`, which renders the full
string without a wrapping width. The C++ ClippedText preparation therefore
preserves one line in both reference-font and shaped paths. Wrapping hid the
counterpart account on an invisible second line during trace-job acceptance.

The customer check compares visible statement glyphs with directly rendered
single-line text and covers raw transfer/malformed rows, original-only tail slots,
scrolling, current recipe changes, independent read permissions, failed-entry
rollback and same-bank return. Default/custom fresh processes preserve complete
facts apart from their checked computer access-log appends and do not rewrite
profile files. Local macOS retail-asset runs use fixed synthetic rule resources
and inspect both raw and current statement captures. They verify asset integration,
not native executable, physical-input or full gameplay parity. Shared log-tool
targeting now uses selected Proxy admission and typed financial references/physical
slots. The task contract checks owned-bank deletion, retained originals, foreign
targets and current-account refusal without money/credential/RNG changes. Current
recipes remain immutable. [Shared tool contract](../content/logs.md#live-log-tools).

## Ordinary financial generation

RecordGenerator::GenerateRecords `0x081549f0` passes canonical age through social,
criminal, academic and financial generation in that order. Financial generation
`0x08152980` does not use the age argument in the recovered body.

R(n) denotes the native integer draw in 0..n-1. Integer conversions below truncate
toward zero; signed_hundreds(n) is trunc(n/100)*100, not floor division.
Normal denotes the existing twelve-draw clamped normal approximation, with the
recovered stores and extended arithmetic rather than a library distribution.

It first chooses a real TYPE-8 bank, then draws credit `c = trunc(normal(10,10))`
and a cash factor `f = binary32(normal(1000,500))`. Loan is zero when c>=10.
Otherwise it is
`max(0, signed_hundreds(trunc(normal(10-c,5) * 1000)))`. It creates an account
for the person with cash `trunc((c-6) * f)` and that loan, and stores c as the
person's credit rating. The call at `0x08152a7d` enters `GeneratePassword`
`0x0813fd80`, which retries vacant slots in the allocated wordlist before account
allocation. The cash product stays in x87
extended precision until integer truncation; there is no product binary32 store.
Person creation adds the loan to cash to obtain the account balance. Negative
cash or balance must not be silently normalized away.

For a positive resulting balance, the generator also seeds transaction history.
Its cursor starts at the current world date and repeats while strictly before
midnight 24 March 2010, as confirmed through Date::Before `0x08120f30`. Each
iteration chooses another eligible bank/account. Empty accounts, the player
owner and the same account skip the amount/log branch. An eligible pair draws
an amount using binary32 normal arguments obtained from balance times binary32
0.3 and 0.2, truncates the result and reduces it to signed multiples of 50 using
division toward zero.
Only a positive amount creates logs. No account balance changes occur here.

The paired seeded logs have types 6/7, current history-cursor date, the originating
bank IP, the person's name, suspicious=0, counterpart bank/account in data1 and
the decimal amount in data2. Both data3 fields contain the initiating person's
name. After every iteration, including skipped ones,
RecordGenerator::GenerateRecord_Financial `0x08152980` calls
NumberGenerator::RandomNumber `0x08143e80` with bounds 14, 24 and 60 in order.
The calls feed Date::AdvanceDay `0x08121130`, AdvanceHour `0x08121210` and
AdvanceMinute `0x081212d0` on the 30-day calendar. An all-zero step can leave
the cursor unchanged. The default `org.hackerelite.base:records.financial` rule
scales one draw for each bound and passes the three increments to
`advance_date`. The [financial vectors](../../tests/financial_world.py)
compare the complete dated logs and resulting RNG state.

LogBank::AddLog `0x0811b7b0` appends the visible AccessLog and copies it into the
same index of a separate original-log array. AccessLog::SetProperties
`0x0811aef0` and its copying overload `0x0811b000` retain date, type, source,
identity, suspicious and all three data fields. Initial history must not be
implemented as transfers, since that would change balances and later rules.
Initializing it after the standalone start-date warm-up would produce no native
prehistory. Opening order and missing-state policy therefore need an explicit
adaptation rather than a claim of native seeded-world parity.

## Type-3 offer generation

MissionGenerator::Generate_FindData `0x0813b7f0` selects a TYPE-8 computer and
calls Generate_FindData_FinancialRecord `0x0813a8b0`. The latter asserts that the
target is a BankComputer. The common numeric contract is:

1. Draw d=trunc(normal(5,2)). Below 5, draw payment from normal(6000,1800), then
   set difficulty to 5. Otherwise draw payment from normal(1200*d, variation),
   where variation is binary32 of the extended integer mean times binary64 0.3.
   The payment result is truncated directly from x87 to signed integer, without
   the criminal generator's intervening binary32 result store.
2. Draw r=R(2); automatic acceptance is min(difficulty+r,10).
   Minimum viewing rank is min(difficulty,10). Round the integer payment to signed
   hundreds. Maximum Contact payment truncates the extended payment*binary64 1.1.
3. Select a real target account. Its absence asserts. An owner equal to the
   registered player handle returns no job, without a reroll or subtype draw.
4. Consume R(3) to select Balance, Loan or TraceTransfer.

The 0.3 and 1.1 operands were read at `0x081b8988` and `0x081b29c8`. Disassembly
at `0x0813a921..0x0813a9a2`, `0x0813aa8a..0x0813aaac` and
`0x0813aeb1..0x0813aede` establishes truncation, stores and extended products.
Use the existing [numeric mechanisms](task-arithmetic.md), not host double
approximations or a different random distribution.

Balance and Loan create no financial mutations. Their objective contains the
source bank/account and exact raw mode. They use `Unused` for the third native
completion field. Their briefs name the source owner and account number.

The three native descriptions are `Find financial details of one of our
associates`, `Client interested in financial data on an enemy` and `Trace a
recent balance transfer`. Contact's target answer is `Nobody you would know.`
and its money reason is `The data is highly personal, and well protected`.
The generator supplies no separate security-information answer. Display wording
belongs in catalogs; Balance, Loan, TraceTransfer and Unused are raw protocol data.

TraceTransfer selects another eligible bank/account, rejects the same account
and rejects either endpoint in the player's account list. These checks occur
without rerolling. Player::IsPlayerAccount `0x08165d70` compares complete
bank/account references, independently of owner text. Then:

- Draw normal(1000000,700000), truncate and round to signed multiples of 100000.
- Add that amount directly to the source balance before calling TransferMoney.
- Invoke the transfer as the source account's canonical person. Retain the
  receiver's owner name in the mission's third completion field.

BankAccount::TransferMoney `0x08108360` rejects missing accounts, nonpositive
amount or insufficient source balance. On success it debits/credits the two
accounts and appends types 6/7 with current date, source bank IP and acting name.
Data1 holds the counterpart reference, data2 the amount and data3 the counterpart
owner. These data3 values differ from seeded history. The generator ignores the
return value, so its preceding credit must not be silently rolled back merely
because TransferMoney returns false. Disassembly at `0x0813b53e..0x0813b5ac`
confirms the credit and unchecked call before offer construction.

TransferMoney separately schedules a BankRobberyEvent two minutes later when
the source is not a player account, the receiver is, and the actor is the player.
That check precedes transfer validation. The generated trace job excludes both
player endpoints and uses the source person, so it does not take this branch.
This does not authorize a general player transfer API before original-log editing,
delayed-event and terminal-session outcomes are implemented.

After a successful subtype branch, consume R(96) hours and R(60) minutes for
backdating, even when live play discards that date. Initial offers retain it.
Live offers receive current time in CompanyUplink::CreateMission `0x08103920`.
The GOG Linux x86 factory at `0x0813a8b0` calls NumberGenerator::RandomNumber
`0x08143e80` for the acceptance, subtype and backdate draws. The default
`org.hackerelite.base:missions.generate` rule scales one 31-bit draw per call.
The [independent vectors](../../tests/financial_mission_generation.py)
compare the resulting ranks, objectives, dates, ordering and RNG.
The generator sets type 3, employer/contact/terms, description and public/private
briefs, Contact target/reason text and the source bank link. It sets no due date
or account/password code grant. Publication and offer-date insertion use the
existing common mission path.

### Player-name and registered-account cutoffs

A local Ghidra replay of the pinned GOG Linux x86 game entered
`Generate_FindData_FinancialRecord` at `0x0813a8b0` with an employer and source
bank already selected. It ran the compiled bank and account selectors at
`0x0815a0d0` and `0x08109090` and the registered-account check at `0x08165d70`.
The adapters supplied the computer, account and registered-reference indexes,
libc samples and string operations. Draws are counted from factory entry.

| Staged selection | Draws | Registered references checked | Result |
| --- | ---: | --- | --- |
| Source owner matches the Player handle | 26 | None | Null return before subtype |
| TraceTransfer selects the same account twice | 29 | None | Null return after receiver selection |
| TraceTransfer receiver is registered | 29 | Receiver | Null return |
| TraceTransfer source is registered under a different holder name | 29 | Receiver, then source | Null return |
| TraceTransfer receiver has the Player's name and an unregistered reference | 29 | Receiver, then source | Reached the amount generator |

The last four cases selected the receiver bank and its account before the
cutoff. Their account numbers were equal. The distinct bank addresses
distinguished the references, and the positive control's registered list
contained the same number at a third bank. The four declines preserved both
balances and returned before any amount draw or offer construction. The
positive control stopped before the amount draw. Standalone's
`financial-mission-generation-contract` compares offers, balances, logs and
final RNG against [independent vectors](../../tests/financial_mission_generation.py).

## TraceTransfer receiver storage

Generate_FindData_FinancialRecord `0x0813a8b0` copies the selected receiver's
BankAccount owner name into a 128-byte temporary and passes it as the third
argument of Mission::SetCompletion `0x08104e80`. The temporary is not the durable
field's limit. SetCompletion requires strlen(newC) <64, copies 64 bytes to
Mission+0x204 and writes a terminator at +0x243. The valid payload is therefore
at most 63 bytes. Disassembly at `0x08104f05..0x08104f36` confirms the comparison,
assertion branch, copy size and terminator independently of the decompiler.
An overlong name asserts before copying; truncation is not a successful native
objective-construction path.

Mission::Save `0x081044b0` and Load `0x08104780` serialize this same field through
SaveDynamicString `0x08056bd0` and LoadDynamicStringInt `0x08056950` with capacity
64. The stored length includes the terminator. Save writes up to that capacity;
Load rejects lengths above it. Native malformed-length handling is not a model
for standalone persistence. Retail mission-save import remains unsupported.

IsMissionComplete_FindFinancial `0x08131400` observes the source account first,
then reads this captured third field for TraceTransfer. It does not look up the
receiver's later name or compare the message with transfer-log data3. LowerCaseString
`0x0804fee0` allocates a copy and changes only ASCII A..Z before the substring
check. SetCompletion itself accepts an empty string, which would produce an
always-matching empty needle. Standalone canonical person names are nonempty;
that malformed objective must not become an invented success path.

The typed objective retains the captured name independently of a live person
reference. Its explicit standalone integrity boundary is nonempty
UTF-8, no embedded NUL and at most 63 bytes, preserving the complete name rather
than splitting or silently truncating it. Existing people may have names up to
127 bytes; this finding does not narrow that world contract. Constructing an
unsupported trace objective must fail the checked candidate, preserving money,
logs, offers and RNG. Body 26 stores this bounded field; bodies 24/25 retain the
previous Balance/Loan shape. The recovered 63-byte limit applies only to the
objective, independently of the population name limit.

## Statement and transfer dependencies

These findings were re-read from the pinned program and saved revision above.
They establish native control/data flow and machine arithmetic; no new statement,
transfer or robbery runtime operation is enabled by this recovery.

### Account statement binding and presentation

GeneratePublicBankServer `0x08157500` makes customer page 11 a LogScreen with
TARGET=1, company title, Account Statement subtitle and return page 3. Its admin
access-log page 18 instead uses TARGET=0 and returns to page 16.

| Qualified function | Address | Contract |
| --- | --- | --- |
| LogScreen::GetTargetLogBank | `0x0810f690` | TARGET 0 resolves the connected computer's log bank. TARGET 1 requires a BankComputer, finds the current remote principal's actual RecordBank row, reads Account Number, resolves that exact financial account and returns its log bank. Missing computer/record/field/account asserts; an unknown target aborts. |
| LogScreenInterface::Create | `0x080a3a90` | Register Date/Action headings, fifteen rows at x=15, y=140+15*n, width 400 and height 14, and a bitmap close control at 421,121,13,13. Start at the last visible physical slot. Create a scrollbar when the visible span is at least 15. |
| LogScreenInterface::GetFirstItem / GetLastItem / GetNbItems | `0x080a3430`, `0x080a33e0`, `0x080a3470` | Inspect the visible array only. Count is last-first+1, including interior holes, rather than the number of occupied entries. Empty arrays return first/last=-1 and count=0; leading/trailing holes do not enlarge the span. |
| LogScreenInterface::LogDraw | `0x080a3e60` | Row n reads physical slot baseoffset-n. A hole clears the row. Existing rows use alternating gradients by physical-slot parity, white date/action text and a hover border. Original copies, actor and suspicious flag do not choose the displayed row or its color. |
| LogScreenInterface::ScrollChange / CreateScrollBar | `0x080a35c0`, `0x080a3840` | Set baseoffset=last-visible-slot-scroll-index. The scrollbar is 420,140,15,225 with fifteen visible positions. Holes remain blank positions; rows are not compacted for display. |
| LogScreenInterface::Update | `0x080a38a0` | Check the visible span each update. A changed span dirties all fifteen rows. Below 15, reset to newest and remove the scrollbar. With an existing scrollbar, update its span and only clamp baseoffset when the last slot moves below it. Appending does not always force an already scrolled view back to newest. |
| LogScreenInterface::LogClick | `0x080a4240` | Resolve the same physical index and actual log bank. A running Proxy shows Denied access by Proxy Server. Otherwise pass that log bank, stable row-button identity and physical index to TaskManager::SetProgramTarget. Clicking does not navigate to the counterparty in a transfer description. The handler itself does not reject blank rows before task dispatch. |
| LogScreenInterface::CloseClick / EscapeKeyPressed / Remove | `0x080a4420`, `0x080a4500`, `0x080a3730` | Close/Escape follows the configured next page on the same computer. Remove retires headings, fifteen row registrations, scrollbar and close control. Existing same-bank navigation preserves authentication. |
| Date::GetShortString | `0x08121b40` | Render hour/minute as two digits, followed by unpadded day-month-year: HH:MM, D-M-Y. |

AccessLog::GetDescription `0x0811a970` supplies the Action column. Type -1 is
`[Log Deleted]`. Types 2/3 describe incoming connection establishment/closure;
4 describes opening a connection to data1; 5 describes source routed to data1.
Other types, including ordinary type-1 account adjustments, use From source :
data1. Those branches assert if their required data1 pointer is null.

Type 6 formats raw data2 followed by `c transfered to IP`, the first token of
data1, and `, acc no.` plus its second token. Type 7 uses `c deposited from IP`
with the same parsing. Preserve the native spelling and raw amount text. No
integer parsing, receiver-name lookup or data3 display occurs. Null data1/data2
produces Invalid TransferTO log or Invalid TransferFROM log. Native uses an
unbounded two-token sscanf and does not check its return count. Standalone must
bound parsing and explicitly handle malformed compound data rather than reproduce
overflow or uninitialized output; an allocated empty string remains distinct
from a null field in storage.

BankAccount::ChangeBalance `0x08107ff0` adds a type-1 log with source unknown,
the account owner's name, suspicious=0 and the supplied description in data1,
or Unknown when that argument is null. This confirms the current-account adapter:
SessionAccountLog.description represents data1. A statement must resolve that
catalog recipe and wrap it with the generic source description without creating
a second raw bank, balance or log owner. The immutable current-account subset
must not acquire fake successful log editing.

### Current-account paired storage

Read-only reinspection on 2026-11-18 uses the pinned project/program, imported
hash and revision above. LogBank::AddLog at 0x0811b7b0 appends at the visible
array extent for index -1, then constructs a separate original at that index.
AccessLog::SetProperties(AccessLog*) at 0x0811b000 copies metadata and all three
data fields through their setters. LogBank::Save at 0x0811bbb0 retains physical
occupancy and modification information, writing changed originals separately;
Load at 0x0811b450 rebuilds unmodified originals or loads the retained original.
This is not a visible-only statement list. BankAccount::ChangeBalance at
0x08107ff0 emits type 1 with description in data1, while TransferMoney at
0x08108360 emits raw type-6/type-7 pairs directly, bypassing ChangeBalance.

SessionAccountLogBank now owns one mixed catalog/raw paired bank under standalone
body 50. Financial current tags still carry no money or logs. Catalog-backed
purchase descriptions remain SessionText recipes and raw evidence remains
AccessLog. Both visible/original copies validate and participate in complete-world
authority. Existing appenders use the same bank; raw append/restore remain C++
mechanisms, with no new script interface or live transfer admission.

Body 57 gives current and additional Player histories the same mixed value type
and 4,096-slot bound. Earlier current-history wire bodies keep their 256-slot
limit. These are standalone bounds, not recovered native game rules. Identical
catalog pairs retain the old compact flat wire form; raw/different/empty slots use explicit pairs. Older
standalone bodies convert flat catalogs without running Lua or fabricating
receipts. This is structural compatibility, not retail save import. Original
receipt projection does not format catalog data1. The existing statement
controller formats visible catalog/raw rows and preserves physical holes;
current editing uses the shared checked Log Deleter. The
[canonical contract](../content/financial-world.md#current-account-log-storage)
defines shapes, bounds and ownership.

[Record and independent wire checks](../../tests/session_record.py),
[slot/reselected-rule checks](../../tests/session_storage.py),
[customer statements](../../tests/financial_customer.py),
[queued fine confirmation](../../tests/fine_confirmation.py) and existing
purchase/advance/reward checks cover mixed values, original-only changes,
null/empty fields, bounds, malformed pairs, legacy conversion, private reads
and saved continuation. Native execution, physical input/audio and earned
Player transfers/fines remain unverified.

### Settlement arithmetic and original evidence

BankAccount::TransferMoney `0x08108360` has no same-account exclusion. Disassembly
at `0x08108470..0x081084ac` tests both accounts, amount>0 and signed source
balance>=amount, then performs dword subtract/store followed by dword add on the
destination. There is no destination overflow check or clamp. An aliased source/
destination therefore retains its balance and still appends two logs. Implement
32-bit wrapping deliberately rather than invoking C++ signed-overflow behavior.
The default trace-job rule's earlier same-account rejection remains separate.

Each successful settlement appends a visible/original pair at both endpoints:
source type 6 and destination type 7, current world date, source bank IP on both,
and the canonical acting person's name. Data1 is the opposite bank/account;
data2 is the signed decimal amount; data3 is the opposite account owner. This
differs from seeded history's initiating-person data3 on both sides. Loan values
are untouched. Source/destination aliasing and second-append capacity failure
need explicit candidate tests, including preservation of both original copies.

The trace generator's amount uses binary32 arguments 1000000 and 700000, with
direct x87 truncation to signed integer at `0x0813b4f5..0x0813b521`; there is no
intervening binary32 result store. Signed division/multiplication then rounds to
100000. At `0x0813b544` the source receives a direct dword credit without a
ChangeBalance/type-1 log. The transfer call at `0x0813b5a7` uses the source
owner's canonical Person and its return value is ignored. A refused transfer
must retain that credit and continue offer construction. A provider error or
invalid candidate instead discards the standalone compound operation, not a
partially published bank or offer.

LogBank::AddLog `0x0811b7b0` identifies visible storage at log-bank+4 and its
independent original copy at +0x14. BankAccount's embedded bank begins at +0xd4,
so account+0xe8 is the original array. Both HasTransferOccured overloads
(`0x08107e30`, `0x08108a40`) inspect originals. The name/amount overload matches
incoming type 7 with exact data2 amount and data3 name. The bank/account overload
matches outgoing type 6 and incoming type 7 through counterpart substrings plus
exact decimal amount; its flag selects either-side versus both-side evidence.
These are not statement filters or permission checks.

#### Player identity in transfer receipts

Read-only reinspection retains the pinned Linux reference and revision above.
WorldGenerator::GeneratePlayer 0x08155e70 constructs the Player, calls
Person::SetName with PLAYER, then Agent::SetHandle with the registered handle.
BankAccount::TransferMoney 0x08108360 passes the acting Person's name at +4 to
AccessLog::SetProperties for both receipts. Its data3 setters separately use the
opposite BankAccount's owner at +4. The Player actor and a Player account's owner
are therefore different values even when they participate in the same transfer.

Settlement captures its typed actor through SessionState::actorFacts. The actual
Player writes PLAYER in both original/visible log owners; an NPC writes that
person's canonical name. Data3 retains the counterpart account owner, including
the registered Player handle. An NPC sharing that handle does not acquire Player
authority. Existing log owners stay unchanged; new transfers use the typed actor
without adding a host API or changing the save schema.

The [settlement](../../tests/bank_transfer.cpp) and
[Player submission](../../tests/player_bank_transfer.py) checks compare complete
candidates, including exact raw originals, Player/NPC identity, aliasing, signed
wrapping, selected admission, saved continuation and failure rollback. The
[customer-page check](../../tests/bank_transfer_page.py) exercises the actual
Player operation. [Generated type-7 UI continuation](account-change-missions.md#generated-paid-ui-continuation)
checks exact receipts and complete worlds across assigned/transferred/paid restarts
with default/custom rules and tracing off/on.
The [additional-account fine journey](fines.md#earned-additional-account-payment)
also retains actual receipt matching, saved confirmation and two daily boundaries.
These local synthetic checks do not establish native execution or physical-input
parity.

### Selected NPC settlement candidates

The bank.transfer behavior separates native amount/funds decisions from the
wrapping and paired-log mechanism. prepareNpcBankTransfer accepts complete
FinancialAccountReference endpoints and a nonzero canonical population PersonId.
This request cannot name the registered Player object. A population person's
display name can equal the registered handle without acquiring that identity.
The native trace factory's source-person call fits this bounded NPC operation;
Player attempts use the separate admission parent described below.

Default Lua reports unsupported for an unknown financial domain. For a known
domain it preserves native refusal for missing accounts, nonpositive amounts and
insufficient signed source balance. Current and additional Player references now use the shared balance/raw-pair
mechanism described below. Replacements may change refusal policy, including zero/negative amounts
or overdrafts; canonical writable references remain a C++ integrity requirement.

C++ resolves actor/owner text, captures date, performs debit then credit with
defined dword wrapping and appends independent type-6/type-7 visible/original
pairs. Self-transfers preserve balance and append both records. Both log sources
are the initiating bank IP; data1 is the counterpart reference, data2 the signed
amount and data3 the counterpart owner. A private copy of every affected bank
preserves order, allocation cursors, loans and other financial facts. The caller
receives a complete validated world candidate only for transferred, and owns its
publication guard. Ordinary refusal returns no candidate and leaves the caller's
already-prepared world intact, which matters for the trace factory's pre-credit.

[The focused check](../../tests/bank_transfer.py) compares complete encoded states
against a separate signed-64 normalization and explicit log oracle. It covers
cross-bank and aliased endpoints, raw/original preservation, canonical actors,
unknown/empty/missing/current facts, replacement inputs and decisions, typed
instruction failure, cancellation, incompatible providers and first/second append
failures. Capacity errors retain the input money, logs and RNG, including a self
transfer with room for only one pair. These are synthetic macOS candidates;
live generation, transfer UI, player-theft events and paid TraceTransfer acceptance
remain separate. [Public contract](../content/financial-world.md#npc-bank-transfer-candidates).

### Player settlement and transfer controls

Fresh read-only calls to the same Linux program, hash and revision above recover
the customer transfer form and actual-Player settlement call. No native execution
or annotations were performed.

| Qualified function | Address | Observed contract |
| --- | --- | --- |
| WorldGenerator::GeneratePublicBankServer | `0x08157500` | Management's Transfer option opens dialog 7 at threshold 10. Creates source/target/amount fields, Transfer script 10, Cancel to page 3 and result pages 8/9. |
| DialogScreenInterface::Create | `0x08097a80` | Widget 9 reads the current remote Name's record field, registers a text-only source control and also makes it editable. Widget 3 registers editable target/amount fields. Widget 8 dispatches ScriptButtonClick. |
| DialogScreenInterface::ScriptButtonClick | `0x08098820` | Runs the encoded script ID, then a next-page value only when not -1. Transfer uses script 10 and -1, so the script owns result navigation. |
| DialogScreen::DialogScreen | `0x0810e0b0` | Initializes Return/Escape target names to null. The bank's transfer construction sets neither. |
| DialogScreenInterface::ReturnKeyPressed / EscapeKeyPressed | `0x080985d0` / `0x08098380` | Dispatches only a configured widget name. The transfer form has no configured keyboard default. |
| keyboard | `0x08050e80` | Tab selects the next editable control. Escape edits a focused editable caption before remote-page handling. An unhandled Return falls back to that caption's key handler. |
| textbutton_keypress | `0x08054280` | Appends ordinary bytes/newlines, removes the last byte on Backspace and clears the caption on Escape. It does not clear a placeholder on the first typed character. |
| EclHighlightButton / EclHighlightNextEditableButton | `0x081780d0` / `0x08178270` | Focus changes no caption. Tab follows editable registration order, including the source widget without mouse callbacks. |
| ScriptLibrary::Script10 | `0x080623c0` | Reads source/target/amount captions, truncates protocol bytes, parses a signed amount, applies the Player-account/Proxy gate and calls TransferMoney as the actual Player. |
| BankAccount::GetAccount | `0x08108230` | Resolves the exact bank IP, requires a BankComputer and looks up the account's exact string tree key. Account strings are not parsed as integers. |
| Player::IsPlayerAccount | `0x08165d70` | Compares the complete bank/account reference against the Player's saved account list. Human owner text is irrelevant. |
| BankAccount::TransferMoney | `0x08108360` | Schedules the separate theft gate before ordinary refusal, then performs signed wrapping debit/credit and paired actor logs. |

The form has four label/value rows. Labels start at x=100 and values at x=250,
with y=150/200/230/280 and heights 15. Values are 200 pixels wide. The source
value initializes from Account Number in the connected bank's current login
record; it remains registered as editable. The script reads that control's
current caption and performs no equality check against the login Name. Therefore
a controller must not silently replace the submitted source with the login's
account. Source bank identity always comes from the connected Computer.
The three other fields start with Fill this in. Transfer and Cancel are at
x=250/350, y=330, width 80, height 15.

Script10 truncates target IP to 23 bytes and both account strings and amount to
15 bytes. It uses sscanf with %d for the amount, so an in-range signed decimal
prefix may have leading whitespace/sign/zeros and trailing text. Disassembly at
`0x08062494..0x080624b0` shows no conversion-result check and no initialization
of the destination local. Failed or overflowing conversion does not establish a
stable native amount. Standalone input handling must reject those cases rather
than invent a value. The exact target-account or amount placeholder returns
without settlement. Target IP is not included in that placeholder guard. Exact
account tree lookup means 03, +3 or whitespace must not silently become account 3.

For a source outside the Player account list, a running Proxy shows Error /
Denied access by Proxy server and retains the form without calling settlement.
A listed source bypasses this check. Successful settlement opens page 8 with
Transfer completed and The transfer was completed successfully. Refusal opens
page 9 with Transfer failed and The transfer was not completed successfully. /
Please contact the bank administrator. Both result pages have OK to page 3.
Cancel returns directly to page 3. These UI flows and catalog lookups belong in
C++; semantic access and Proxy permission belong in selected rules.

The generic keyboard fallback matters because dialog 7 sets no Return/Escape
widget. A focused field receives Escape as clear, and Return as an appended
newline after the dialog declines to handle it. Typing appends to the current
caption; focusing does not replace Fill this in. Tab begins with the source
value and then visits target IP/account/amount in registration order. This also
proves keyboard editing of the source, despite its absent mouse callbacks.
Without an editable highlight, these keys do not submit/cancel this dialog.

LoginInput owns Escape clearing, Tab order and UTF-8 grapheme editing. Its
explicit newline Return configuration needs no submit target and preserves
focused form input; default submission remains unchanged. Native Backspace
removes one byte; standalone editing retains valid UTF-8. Native byte truncation
also changes form captions before access/settlement. The controller publishes
bounded UTF-8 display prefixes while the parser observes the exact raw protocol
prefix, so incomplete UTF-8 cannot silently resolve a different bank.

preparePlayerBankTransfer captures the actual Player without accepting a caller
name or population ID. Its current raw-key/admission/settlement composition is
described below. The pure NPC candidate retains a separate scoped actor contract.
Default/custom settlement checks retain signed arithmetic, cross-bank/self keys,
canonical actors, immutable input and append-failure coverage. TraceTransfer
still uses the scoped NPC operation without changing its credit/offer/RNG order.

### Player bank transfer attempts

Read-only reinspection on 2026-11-18 reuses the pinned Linux program, hash and
revision 1792877132011:770c9b27:4. BankAccount::TransferMoney at 0x08108360
resolves both exact account keys, formats the two 127-byte counterpart strings,
and performs Player membership/identity admission before ordinary refusal.
Its successful branch has no owner-kind distinction: debit source, credit target,
append outgoing type 6, then incoming type 7. Self transfers alias the balance
and append both receipts. Data1 retains counterpart text, data2 the signed amount,
and data3 the opposite account's owner; date, source IP and actual actor name
are captured for both logs. BankAccount::GetAccount at 0x08108230 passes the
submitted key unchanged to the bank tree.

ScriptLibrary::Script10 at 0x080623c0 truncates destination bank to 23 bytes and
source/account/amount to 15, checks exact source Player membership before Proxy,
and passes all retained strings plus the parsed amount to TransferMoney. A false
settlement result navigates to failure page 9 even when TransferMoney already
scheduled an investigation. Result presentation therefore cannot discard that
queue change merely because money was refused.

The shared BankTransferSubmission now carries these raw strings from the form
through C++ session authority, selected bank.robbery-admission and selected
bank.transfer. FinancialBank::findExact compares canonical decimal keys without
normalization. All canonical owner representations support the same wrapping
writes. The current alias uses its existing SessionAccount money and paired
catalog/raw bank; additional Player values retain their own raw owners. The
private NPC settlement operation remains separate from Player attempt admission.
No display-name comparison can acquire the actual Player identity.

The complete Player candidate now retains admitted events on success or refusal;
unsupported or failed preparation discards the transaction. This is the explicit
standalone unsupported adaptation. Known writable targets and bounded appends
remain integrity checks; amount/funds, admission eligibility and delay stay in
selected rules. C++ publication swaps current account, financial values and queue
under the existing full-world/authority guard. Result preflight precedes that
publication for failure pages as well as success pages. Base 0.252.0/runtime v237
records the expanded writable observations; the eight-argument Lua export and
existing bank-event wire shape are unchanged. [Canonical contract](../content/financial-world.md#player-bank-transfer-attempts).

[The owner/attempt oracle](../../tests/player_bank_transfer.py) covers all endpoint
kinds, self transfers, signed arithmetic, exact unresolved keys, Player/NPC actor
identity, pre-refusal admission, custom child rules, first/second append bounds,
queue limits, cancellation and private codec continuation. Existing settlement,
[session authority](../../tests/bank_transfer_access.cpp) and
[controller checks](../../tests/bank_transfer_page.cpp) cover scoped publication,
primary-account receipts/attempts and failed success/failure presentation.
Additional-account opening and complete type-7 paid
gameplay remain unfinished. Synthetic local checks do not establish physical
input, audible or native pixel parity.

### Scoped live transfer authority

[The session command](../../src/game/session_bank_transfer.cpp) now binds the
existing numeric customer and selected management grant to the connected source
bank. The submitted source number remains independent of the login number.
The independent bank.transfer-access provider implements the native level/source
membership/Proxy conditions before selected bank.transfer settlement. See the
[public contract](../content/financial-world.md#player-bank-transfer-authority)
for exact inputs, outcomes, failure behavior and integrity guards.

C++ captures the complete world, session/access/security ownership and cancellation
before presentation preflight. Publication rechecks those captures, adopts the
whole financial domain once and reruns no rule. Refused/unsupported/denied results
consume the command without world effects. Current-account settlement and theft
consequences remain unsupported. No transfer action creates a Monitor event in
Script10; this command does not invent one.

The authority check covers default thresholds/Proxy bypass and actual reference
membership versus a matching owner name, explicit replacements, fresh VMs,
safe provider/limit failures, numeric-login binding and an edited source within
the connected bank. Full-record comparisons cover dropped/consumed/moved/stale
commands and world, grant, security, registry, cancellation and selection changes.
A fresh process preserves accepted Player original evidence under changed live
permission, restores no grant, and keeps profile bytes/mtimes unchanged during
inspection. The existing settlement oracle checks arithmetic/log mutation. These
local macOS checks do not exercise the form, physical input or native execution.

### Customer transfer presentation

The [payment view](../../packs/hacker-elite/src/ui/screens/bank_transfer.lua)
selects dialog 7's layout, field order, messages and result navigation.
The [amount parser](../../packs/hacker-elite/src/ui/bank_amount.lua) handles the
signed decimal prefix. [BankTransferPage](../../src/app/bank_transfer_page.cpp)
preserves raw lookup keys and preflights the selected result before committing
the command. See the [form contract](../content/financial-world.md#customer-transfer-controls)
for keyboard handling and the UTF-8 display adaptation.

MessageScreenInterface::Create at `0x080a5400` places the body at 50/120 with a
400-by-245 extent, reveals it over 2000 ms and centers the acknowledgment using
20+10*caption-byte-length at y=370. ReturnKeyPressed at `0x080a5890` follows the
configured next page, so transfer results acknowledge to page 3. The controller
preflights full result text and controls before publishing money/evidence; a
failure restores the original field identities, Tab order and callbacks.

The selected controller check covers default/custom access and missing-account
settlement decisions, edited source, native input/amount boundaries, caption
truncation, result timing and malformed-result rollback. It compares complete
accepted records with explicit paired Player evidence. A fresh process retains
money/evidence, requires login again and uses the newly selected permission rule;
inspection leaves profile bytes and modification times unchanged. The focused
Desktop customer case checks management entry/cancel and same-bank grant
retention. Shared input/settlement/authority and native-text checks retain their
own contracts. Before migration, synthetic and local GOG-asset form/success/failure captures were
inspected for geometry, clipping and readable native fonts/theme on the macOS
host. The GOG dataset uses Windows/Linux archive precedence, including patch.dat
for graphics/theme.txt. No retail executable was run; native pixel parity,
physical input and audible output are not established.

### Deferred player-theft gate

TransferMoney schedules BankRobberyEvent two minutes later when the source
reference is outside the player's account list, the destination is in that list
and the actor is the actual Player object. Canonical identity and complete
bank/account references matter; matching a human owner caption is insufficient.
The schedule call at `0x08108724` jumps back to validation at `0x08108470`.
Consequently even a refused transfer attempt can schedule this event.

BankRobberyEvent::Run `0x08168f70` checks original source type-6 and destination
type-7 evidence. A matching counterpart bank/account substring and exact amount
on either side causes Game::GameOver with a disavowal reason naming the source
computer. It does not require a matching log date, actor, suspicious flag or
data3, so earlier matching evidence can affect a later attempt. With neither
match it applies +150 Uplink and zero Neuromancer score. Clearing only visible
statement rows does not remove this evidence.

The selected evidence query below now implements the event's receipt decision.
Primary-account transfer/admission composition is implemented above. Current-account
log editing and additional-account opening remain unfinished. Captured robbery events now use
selected outcomes and checked terminal publication below. Dialog parsing is
implemented separately.
The generated NPC trace job excludes both player references and uses the source
Person; its settlement does not require enabling this player-theft path.

### Selected bank robbery evidence

Read-only reinspection on 2026-11-18 uses the pinned project/program, imported
hash and revision above. BankAccount::TransferMoney at 0x08108360 confirms
Player identity/list membership and scheduling before ordinary settlement
validation. BankRobberyEvent::Run at 0x08168f70 confirms source-first original
scanning, then destination, and caught on either side. Unlike HasTransferOccured
at 0x08108a40, it skips null data1/data2 rather than asserting, and does not require
both endpoints. The amount is exact signed decimal text; counterpart tokens are
independent substrings, including fragments of a longer account number. No date,
actor, suspicious or data3 check participates. Earlier matching evidence can catch
a refused later attempt. With no match, native awards +150 Uplink and zero
Neuromancer; that consequence is separate from this read-only query.

BankRobberyEvent::SetDetails at 0x08168890 copies all four bank/account strings
independently, checking each length against 127 bytes. It performs no numeric
conversion and permits empty strings. BankAccount::GetAccount at 0x08108230
passes the captured account key to BTree<BankAccount*>::GetData at 0x080628e0;
LookupTree at 0x08062890 compares it with strcmp. Run passes the retained tokens
directly to strstr. Thus 12 and 012 are distinct lookup keys and distinct
counterpart fragments. Even an unsuccessful lookup can leave a queued attempt,
because admission precedes settlement validation. This query preserves those
strings rather than reconstructing them from standalone numeric references.

The selected bank.robbery provider now owns that matching/order policy. C++
scopes lazy, owned captures to the two exact bank/account keys, validates log values,
preserves holes/originals and errors, and transports raw keys plus a signed amount.
Only byte-identical endpoint pairs reuse one immutable capture. All four strings
retain the native 127-byte limit; standalone UTF-8/no-NUL validation does not
normalize them or create live accounts. Unavailable history maps to unsupported;
known missing accounts follow the native skip.
These availability distinctions and replacement outcomes are standalone API
choices defined in the [canonical contract](../content/financial-world.md#selected-bank-robbery-evidence).
No default rule is reapplied after replacement.

[Checks](../../tests/bank_robbery.py) compare an independent synthetic oracle for
source/destination order, missing/unavailable/empty banks, visible-only edits,
original holes, null fields, exact amounts, signed extremes, substring fragments,
ignored metadata, deferred errors, alias capture and immutable inputs. Full
4,096-slot banks and maximum-length data exercise declared bounds. Independent
vectors preserve empty/nondecimal/padded/signed/UTF-8 keys, case-sensitive aliases,
127/128-byte boundaries and malformed strings. A replacement observes literal
keys and separately captures decimal equivalents through the unchanged string export.
Custom outcomes, fresh VMs, module/side/slot/field scope, invalid outcomes,
late failures, typed resource limits and cancellation exercise the public API.
These checks do not execute native gameplay. Selected private admission and
outcomes and dispatch are implemented below. Current-account transfer writes
remain unfinished; this query grants no live transfer authority.

### Selected bank robbery admission

Read-only reinspection on 2026-11-18 uses the pinned project/program, imported
hash and revision above. BankAccount::TransferMoney at 0x08108360 formats both
counterpart strings into 128-byte buffers before checking Player membership.
Player::IsPlayerAccount at 0x08165d70 joins bank/account with one space into a
64-byte buffer, checks the formatted length and scans the Player's linked text
with strcmp. It does not resolve an account or parse a submitted number.

TransferMoney calls source membership first; destination membership is evaluated
only when source is outside the list. The actual Player pointer is compared only
after destination membership succeeds. Matching a person's displayed name is
insufficient. It copies current time, calls Date::AdvanceMinute at 0x081212d0
with 2, captures the original date/request, sets the independent run date and
schedules before testing missing endpoints, amount below one or source funds.
No admission branch draws RNG or changes money/logs. Native buffer overflows
assert rather than silently truncating; the standalone adapter rejects them.

The selected bank.robbery-admission rule now owns short-circuit eligibility and
the +120-second standalone deadline. C++ captures canonical actor identity and
exact joined link text, with unavailable history remaining explicit. It stages
one existing body-51 queue entry and validates the complete private result.
The existing uint32 clock rejects overflow rather than wrapping. Default facts
and custom policy use the same public activation/host API, with no C++ fallback.
The [canonical contract](../content/financial-world.md#selected-bank-robbery-admission)
defines observations, bounds and deliberate custom differences.

[The independent oracle](../../tests/bank_robbery_admission.py) covers the full
identity/membership gate, padded and additional account keys, same-name NPCs,
negative/zero/positive amounts, deferred unavailable history, both native buffer
bounds, clock/queue limits and complete-world/codec preservation. Replacements
exercise fresh VMs, suppress/changed eligibility and deadlines, module/side scope,
late and repeated writes, invalid host calls and resource/cancellation failures.
This remains a private queue candidate. The Player attempt parent above now
composes it with settlement; saved dispatch and outcome publication use the
separate integration below. Native gameplay has not been run.

### Selected bank robbery outcomes

Read-only reinspection on 2026-11-18 uses /Users/alex/Uplink.gpr,
/Linux/uplink.bin.x86, x86:LE:32:default/gcc, image base 0x08048000 and imported
SHA-256 ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d,
revision 1792877132011:770c9b27:4.

BankRobberyEvent::Run at 0x08168f70 follows either matching original receipt to
World::GetVLocation for the captured source bank, then VLocation::GetComputer.
Missing location/computer asserts. The reason concatenates the current World's
long date and source computer name, with these literal line breaks:

```
Disavowed by Uplink Corporation at <processing date>
For attempting to steal money from <source computer name>
```

The final line also ends in a newline. The saved attempt date does not supply
the reason date. With no receipt match, Run calls the actual Player
Rating::ChangeUplinkScore with 150, followed by ChangeNeuromancerScore with 0. The zero call is retained.
This branch needs no source-computer lookup.

Game::GameOver at 0x0805b5d0 sets terminal game state, allocates a GameObituary
only if absent, sets its reason and calls Evaluate. It does not reset existing
demo/warez flags. GameObituary::Evaluate at 0x0805c430 recaptures current handle,
linked money, ranks, counters, mission mask and gateway value; its existing score
formula and warez-zero behavior belong to the shared obituary rule.

The selected bank.robbery-outcome parent now owns receipt-result decisions,
clear deltas and reason identity. C++ composes selected query/rating/balance/
obituary mechanisms in a private state, defers source lookup, preserves exact
raw account keys and captures original evidence from each financial owner.
C++ owns the zero speed and future terminal handoff. The default catalog key is
org.hackerelite.base:bank.robbery.disavowed.reason. The stateless host API,
availability distinctions, custom choices and private failure semantics are
standalone adaptations defined in the [canonical contract](../content/financial-world.md#selected-bank-robbery-outcomes).

[Checks](../../tests/bank_robbery_outcome.py) cover default receipt outcomes
across current/Owned/additional Player accounts, visible-only/original-only
history, exact keys, signed extremes, deferred missing context, ordered rating
calls including zero, replacement parent/children, preserved terminal flags,
codec round trips, immutable inputs and late child rollback. These private checks do not run native gameplay. Live dispatch and terminal
publication use the separate integration below.

### Live bank robbery dispatch

Read-only reinspection on 2026-11-18 reuses the pinned identity and revision
above. EventScheduler::UpdateProcessEvents at 0x08169b70 detaches the strictly
due prefix, calls each event's Run in order and destroys that event. It does
not check GameOver between callbacks. Its return compares the post-detach
remaining count with the final pending count. EventScheduler::Update at
0x08169ce0 stops when that result is false and otherwise permits one more pass.
BankRobberyEvent::Run at 0x08168f70 retains the receipt, rating and GameOver
branches recovered above. No database mutation or native execution was used.

SessionSecurity now composes selected robbery outcomes in that shared mail-first
scheduler. Unsupported outcomes reject the private world rather than consuming
the event. Opening permits captured pending events; additional-account opening
remains unsupported. Current-account editing now uses the
[shared tool](access-log-tracing.md#log-deleter-work). The existing completeTerminal save-before-publish
mechanism and Frontend Disavowed/report route own durable terminal publication.
[The canonical contract](../content/financial-world.md#live-bank-robbery-dispatch)
defines ordering, atomic failure and the unchanged script/storage boundary.

[Dispatch checks](../../tests/bank_robbery_dispatch.cpp) cover saved opening,
strict due boundaries, ordered repeated/fatal/clear outcomes, mail-first effects,
changed rule selection, unsupported/late failures, stale publication, failed
terminal saves and frozen continuation. [UI checks](../../tests/seizure_ending.cpp)
exercise both seizures and robberies through presentation/save rollback,
Disavowed, Return and report reload under failing live rules. These local
synthetic checks do not establish physical input, audible or native pixel parity.

### Saved bank robbery events

Read-only reinspection on 2026-11-18 uses the pinned project/program, imported
hash and revision above. BankRobberyEvent::Save at 0x081684d0 writes the common
UplinkEvent header, four dynamic strings bounded by 128-byte buffers, the
four-byte signed amount and a separate attempt Date. Load at 0x081685a0 reads
the same fields, rejecting failed reads; its older retail branch reads fixed
128-byte string buffers. GetID at 0x081683b0 returns EVT_BANK. UplinkEvent::Save
at 0x0816eeb0 persists the event's own run Date. SetDetails at 0x08168890 copies
the attempt date independently; it is not reconstructed from the deadline.

Standalone body 51 maps these facts to BankRobberyEventData inside the existing
WorldSchedule, sharing BankTransferSubmission validation with the read-only query.
The existing sequence cursor, ordering, 256-event bound and two-slot owner remain
unchanged. The standalone uint32 dates and UTF-8/no-NUL boundary follow existing
session storage; this is not a retail save importer. Missing historical accounts,
raw empty/nondecimal keys, signed amounts and independent dates remain captured
facts. C++ validates structure and complete-world ownership, with no Lua API or
new game rule. [The canonical contract](../content/financial-world.md#saved-bank-robbery-events)
owns exact shapes and bounds.

[Codec checks](../../tests/session_record.cpp) cover separate dates, amount
extremes, ordered repeated attempts, original-world comparison and failed insertion.
[Wire/slot checks](../../tests/session_storage.py) cover strict fields/types,
127/128-byte keys, absent/extra payloads, legacy/future bodies, queue bounds,
read-only inspection, changed-rule resaving and corrupt newest-slot rejection
without Lua or file mutation. Saved live opening and dispatch now use the
separate integration above. Known additional accounts now open through the
[checked Finance boundary](../content/financial-world.md#current-account-selection-candidates);
no native gameplay was run.

### Implementation boundary

Shared log storage, scoped statement reads, read-only presentation and NPC
settlement candidates are integrated.
TraceTransfer generation, typed objectives and deferred claims are integrated;
paid generated-trace gameplay acceptance remains planned:

| Owner | Contract |
| --- | --- |
| Shared log storage | Financial accounts and optional computer logs share AccessLog/AccessLogPair/AccessLogBank values. Body 25 adds optional computer logs; bodies 1..24 retain unknown computer logs without preparation. Financial nested JSON and the current SessionAccount log owner are unchanged. Sparse visible/original values remain independent through record/storage round trips. No automatic writes or statement operation is enabled by this storage boundary. |
| Selected authentication and C++ authority | Authentication v9 adds bank.statement.read / RemoteOperation::ReadBankStatement. Lua owns the default threshold. GameSession::remoteBankStatement shares the account reader's canonical lookup under current full-principal/connection/credential scope and returns owned raw log pairs or current purchase-log recipes. Missing authority/data differs from a prepared empty bank. Snapshots supply no later editing authority. |
| C++ log controller and catalogs | LogScreenPage shares physical-slot rows, action/date formatting and scoped callbacks across computer logs, owned account logs and current catalog recipes. remote.logs.statement.subtitle owns Account Statement. Same-bank close and scoped Proxy-gated typed task targeting are implemented; current recipes remain read-only. No Lua presentation behavior is added. |
| Selected bank.transfer rule | bank-transfer-v1 selects amount/funds/refusal decisions for NPC requests. C++ resolves canonical actor/account facts and prepares atomic wrapping balances and paired raw logs without a second funds policy. Current-account raw writes and Player-account transfer/theft paths remain unsupported. Candidate publication belongs to the caller; no offer subtype or player UI is enabled here. |
| missions.financial-query and missions.board | Body 26 retains captured receiver names with the proven 63-byte bound. Board v5 authors them; query v2 uses ASCII-insensitive matching and requires source facts before matching. Mail v8 owns retry/common rewards. |
| missions.generate | Generation v9 retains selection, extended amount truncation, pre-credit and unchecked ordinary refusal. The selected NPC settlement candidate, captured name, offer and RNG publish together. Primary Player attempts use the separate admission parent; complete type-7 consequences remain gated. |

Default and replacement rules must use ContentSet::activate. Preparation should
publish source credit, settlement/refusal, log pairs, offer and RNG as one checked
candidate. Preserve an ordinary refused transfer separately from a rule failure.
Do not expose mutable account/log pointers or route UI through Lua. Bank statements
must not grant new credentials, reveal counterparty ownership directly, select
Finance's account or reinterpret historical log payloads as live authority.

## Empty financial target pool

Read-only checks on the pinned Linux program at revision
1792877132011:57ded7a6:3 confirmed both callers of the bank selector.
Generate_FindData (0x0813b7f0) calls GetRandomComputer (0x0815a0d0)
with mask 8 before passing the result to Generate_FindData_FinancialRecord
(0x0813a8b0). The type-7 dispatch at 0x0813ee60 calls the same selector twice
in order before calling Generate_ChangeAccount (0x081335f0).

GetRandomComputer resolves each name in computer-index order and filters
by mask, running state, targetability and Government ownership. When its
filtered list is empty and its global index is present, it draws a company.
GenerateComputer (0x0815a050) selects GeneratePublicBankServer (0x08157500)
for mask 8. The factory registers the new bank before returning it. The first
selector therefore has no extra bank draw, and the second sees the new bank
in the current computer index. The factory starts with no customer accounts.

The [standalone generator](../content/mission-generation.md#financial-generation-policy)
keeps the birth and proceeds through the terms draws. It declines when the
native builder reaches a missing account and keeps the resulting RNG.

### Public-bank birth before an empty-account assertion

A read-only replay of the pinned Linux x86 game entered the explicit-kind
dispatcher `0x0813ef50` with one eligible employer and an offline bank.
It used the standalone fixture's portable samples, starting after the
weighted kind draw. The adapters supplied the accepted map coordinates,
the computer and word indexes, screen registration and libc operations.
The replay used the calibrated truncation at `0x08143eb7` after Ghidra's
emulated x87 conversion. [Conversion evidence](session-start-date.md#bounded-draw-arithmetic-across-builds)

The first selector called the compiled public-bank factory, which
registered a new type-8 bank and linked its world location. The factory
seeded its account cursor, generated the administrator password and
left the account tree empty. The type-7 destination selector then drew
from a singleton pool containing that same bank. Both branches
reached their empty-account assertions with a single new bank registered.

| Kind | Portable seed | Bank coordinates | Bank address | Initial account cursor | RNG at bank registration | RNG at assertion |
| ---: | ---: | --- | --- | ---: | ---: | ---: |
| 3 | 2 | (529, 263) | `460.13.257.601` | 689551 | 646284097 | 708578652 |
| 7 | 6 | (302, 208) | `185.196.352.658` | 614790 | 199370389 | 1386316103 |

`account-change-generation-contract` checks both branches against the
[captures](../../tests/fixtures/financial_bank_birth.h), including the
generated password and login difficulties. The standalone check runs both
declines at a live mission-generation deadline, then compares the next
scheduled attempt with and without reopening. Both continuations retain the
new bank. A separate direct retry selects the same mission kind again to check
that its bank selector reuses the saved bank.

### Empty accounts at offer construction

A read-only Ghidra replay of the pinned Linux x86 game ran
`Generate_FindData_FinancialRecord` at `0x0813a8b0`,
`Generate_ChangeAccount` at `0x081335f0` and the compiled
`GetRandomAccount` at `0x08109090`. It staged empty and singleton
account arrays and supplied the bank indexes, libc draws and strings.
The draw counts begin at the offer constructor, after its caller selects
the initial bank or banks. The TraceTransfer count includes the receiver
bank draw inside the constructor.

| Staged case | Account selector calls | Account-index draws | All draws | Native assertion address |
| --- | ---: | ---: | ---: | --- |
| Type 3, empty source | 1 | 0 | 25 | `0x0813b283` |
| TraceTransfer, empty receiver | 2 | 1 | 28 | `0x0813b76a` |
| Type 7, empty source | 2 | 1 | 26 | `0x081338e6` |
| Type 7, empty destination | 2 | 1 | 26 | `0x08133916` |
| Type 7, both empty | 2 | 0 | 25 | `0x081338e6` |

All five reached the assertion with the staged balances intact. Type 3
reached the empty source before the subtype draw. TraceTransfer reached
the empty receiver before checking account references or drawing an
amount. Type 7 finished both account selections before testing either
result, and reported the source first when both were empty.

The standalone `financial-mission-generation-contract` and
`account-change-generation-contract` compare the corresponding draw
boundaries and no-offer outcomes. The standalone rule declines at the
assertion boundary and keeps the earlier draws. The separate empty-pool
fixture reopens and reuses a bank born before the decline.

## Selected financial mission generation

Fresh reads of Generate_FindData, Generate_FindData_FinancialRecord, GetRandomAccount
and GetRandomComputer on the pinned program/revision confirm the selection, branches,
strings and draw order above. The selected missions.generate provider under
mission-generation-v9 implements all three modes through the existing initial/live
attempts. Export signatures and provider-state schemas stay unchanged. C++ exposes
scoped bank/person/reference observations, silent wrapping credit, selected NPC
transfer composition and numeric/trace offer construction. Lua owns filters,
draws, amounts, terms, ordinary-refusal handling and catalog selection. The
[pack contract](../content/mission-generation.md#financial-generation-policy) defines these APIs.

The default retains TYPE-8, running/targetable/Government filters and account
preorder. It compares the source owner name to the Player handle before R(3).
TraceTransfer draws the receiver bank/account before rejecting same or Player
references, without rerolling.
It uses extended normal/truncation and 100000 rounding, direct source credit and
the canonical source person. The selected transfer's ordinary refusal leaves the
credit and still creates the job. Missing/unsupported facts and provider failures
reject. Current-account membership and NPC account ownership use separate
observations. The [empty-pool path](#empty-financial-target-pool) retains the
bank birth and its RNG.

Linux x86 revision `1792877132011:57ded7a6:3` confirms that the source and
TraceTransfer receiver selectors at `0x0813a8b0` each assert on a null
account. GetRandomAccount consumes no account draw for a known empty bank.
The standalone default declines that attempt at the corresponding check and
continues the batch, retaining all earlier draws. An empty receiver has no
source credit, transfer or log effects. The independent vectors cover both
empty-bank positions and subsequent attempts.

TraceTransfer checks Player::IsPlayerAccount (0x08165d70) on both selected
references before drawing the transfer amount. It compares the bank and
account number against the full linked list. The standalone v22 check also
declines an additional Player account with a different holder name at either
endpoint. Numeric queries and type-7 offers retain their separate native
owner-name checks.
[Related type-7 path](account-change-missions.md#empty-public-banks).

Nine missions.financial.* IDs now own the three descriptions/briefs and shared
public/Contact text. Trace wording preserves the native spelling and adjacent
sentences. Briefs identify only the source. The captured receiver stays in the
63-byte objective field. No grant or due date is generated. Body 26 remains the
saved-objective format; known offers/accounts/logs restore without initialization.

[The generation check](../../tests/financial_mission_generation.py) independently
models initial/live selection, normal arithmetic, direct truncation, filters,
preorder, endpoint/owner rejection, subtype/date draws, text and stable insertion
using rational arithmetic and explicit binary32 stores. It compares complete
financial wire values, including wrapped pre-credit, ordinary refusal, successful
same-bank/cross-bank settlement, current-time paired logs and retained originals.
Standalone seed 2854037 at rank 0 reaches a payment below 5500: direct truncation
gives 5499, then 5400 credits; an extra binary32 store would give 5500. This is a
standalone draw-stream vector, not a native libc-seed comparison.

Live publication must include the financial domain. GameSession::commitSecurity
swaps the prepared SessionFinancialWorld with board, messages, schedule and RNG,
after its complete-world/epoch guard. The swap is statically no-throw; statement
and task readers keep references/snapshots rather than pointers into replaced banks.
The scheduled-event wrapper retains ScriptError categories without raw payloads.
[Opening/publication checks](../../tests/financial_opening.cpp) prepare a live
credit/transfer/trace offer, compare the complete committed record to its candidate,
reject a stale duplicate and retain the result across a fresh process. Scheduled
settlement errors leave accepted state and storage unchanged. This closes the
publication omission exposed by statement-to-receiver acceptance, where offers
had advanced while the live bank still held its earlier logs.

Custom cases cover terms/cadence, independent credit/trace publication, selected
transfer refusal/zero-value override, malformed captured names, first/second log
capacity, late errors and nested safe failure categories. Complete accepted records
remain unchanged on failure. Opening checks distinguish seeded historical logs
from current-time generated transfers and verify custom initial balances plus
receipts. These are local macOS synthetic checks. The
[paid financial journey](#default-paid-financial-journey) separately covers generated-trace
UI and recurring rule/catalog continuation. Native gameplay comparison remains separate.

## Deferred completion and consequences

MissionGenerator::IsMissionComplete `0x081325e0` dispatches type 3 to
IsMissionComplete_FindFinancial `0x08131400`. The evaluator parses the stored
source reference, formats the account number as decimal and resolves the actual
account before examining the mode. A missing account asserts, including for
TraceTransfer; it is not a successful or ordinary incomplete claim.

| Mode | Completion predicate | Incomplete response |
| --- | --- | --- |
| Balance | Message body contains the current signed decimal balance. | Results are not accurate. |
| Loan | Message body contains the current signed decimal loan. | Results are not accurate. |
| TraceTransfer | ASCII-lowercased body contains the ASCII-lowercased stored receiver name. | Named person is not responsible. |

These are substring checks, without numeric parsing, token boundaries,
attachments or a proof of account access. For example 100 can match 1000, and
zero matches any body containing 0. Balance/loan are observed at deferred
evaluation, not copied into the offer as immutable answers. LowerCaseString
`0x0804fee0` changes only ASCII A..Z; it is not Unicode case folding. An unknown
mode aborts rather than returning incomplete.

Matched predicates call the common MissionCompleted `0x0812f480`; unmatched
ones call MissionNotCompleted `0x0812f380` and keep the retry path. Common payment
status handling pays all, signed half or no remaining money, adds difficulty to
Uplink score, and uses NEUROMANCERCHANGE[type]. The table at `0x0818fbc0`, read
alongside the indexed load at `0x0812f619`, has zero at type 3. Existing mail,
assignment removal, target-link hiding and UI sound retain their current owners.
ConsequenceGenerator::MissionCompleted `0x08123d90` has branches for types
1/2/6/7 and no type-3 consequence. Balance/loan completion therefore introduces
no extra news, criminal edit or retaliation mission through that dispatcher.

### Standalone Balance/Loan claims

Fresh reads of IsMissionComplete_FindFinancial, IsMissionComplete, MissionCompleted,
MissionNotCompleted, MissionFailed and ConsequenceGenerator::MissionCompleted on
the pinned program/revision confirm this dispatch and consequence boundary.
MissionFailed `0x0812f100` applies -2*difficulty Uplink score and the ordinary failure
message to type 3; only type 20 takes its fine/legal branch. No account mutation,
refund or Neuromancer change appears in that path.

[The authoring/storage/query contract](../content/record-missions.md#financial-mission-objectives-and-claims)
maps objectives to C++ SessionFinancialQuery and body 26. The existing target
retains the bank; account is signed-32. Balance/Loan have no stored numeric answer.
TraceTransfer retains the captured receiver in the third native slot with the
[recovered bound](#tracetransfer-receiver-storage). Bodies 24/25 keep their exact
numeric-objective shape and decode to null receiver; bodies 1..23 do not generate
objectives. Invalid/cross-family fields reject structurally; absent source facts
are a separate delivery-time result. The codec performs no lookup, Lua, RNG or writes.

Selected missions.board under mission-board-v5 authors type-3 offers through
offer plus offer_financial for numeric modes or offer_financial_trace for a
captured trace name. Default admission keeps rank, Contact and upfront payment.
Selected missions.financial-query under financial-mission-v2 receives the claim,
objective and delivery-time balance/loan facts. Default Lua preserves exact
contact/description, signed-decimal numeric substrings and native ASCII-only
receiver-name matching. The comparison never resolves the receiver again.
Missing source facts return unsupported for all modes as the standalone adaptation
of the native assertion. That result cannot produce an incomplete response or
partial reward through the default dispatcher.

world.mail under world-mail-v8 observes the query through financial_result and
owns retry text, payment, scores, hiding and completion. C++ SessionMail captures
values from the candidate's canonical financial domain; no remote grant or saved
customer selection is required. Existing complete-world publication guards cover
account changes between preparation and commit. The predicate has no mutation,
RNG, clock, UI or storage host and activates a fresh selected instance per query.
Its custom policy is distinct from the default native comparison.

The English catalog uses mail.incomplete.inaccurate for numeric failures and
mail.incomplete.not-responsible for trace failures, preserving the native reason
and existing automated-response suffix. Other common response/reward
catalog IDs are reused. No new UI provider/controller or provider-state schema is
introduced. All three ordinary financial modes use this contract; paid generated-trace
gameplay acceptance remains a separate check.

[The financial claim check](../../tests/financial_mission.py) covers independent
signed/zero/extreme/substring vectors, Lua authoring, custom predicates/rewards,
delivery-time changes, retries, common payment statuses and zero moral delta.
Trace vectors include substring acceptance, ASCII case folding without Unicode
folding, complete 63-byte UTF-8 names, missing-source rejection, malformed names,
custom authoring/predicates/rewards, late/stale rollback, exact fresh-process
records and current-provider continuation without inspection writes.
It checks stale and late-failure rollback, missing accounts and separate-process
default/custom continuation under saved and changed live predicates. Complete
saved records and unchanged profile bytes/mtimes remain independent assertions.
[Record validation](../../tests/session_record.cpp) covers typed assignments/offers,
body-23 preservation and malformed fields/modes; [storage inspection](../../tests/session_storage.py)
covers signed-key projection and explicit subsequent saves. These are synthetic
local macOS checks, not generated paid UI journeys or native execution parity.

## Financial bank value mechanism

[FinancialBank](../../src/game/financial_bank.h) owns account values in native
decimal-key preorder. Inserting a unique account retains the existing tree and
updates the allocation cursor only after insertion succeeds. Creation requires
a known cursor. Restore retains an explicitly unknown cursor without guessing
one from account count or maximum number. Zero and signed account numbers remain
raw keys. Lua will own the number draws and collision policy; this value owner
does not draw RNG or retry creation.

OwnedFinancialAccount holds a nonzero person reference, signed balance/loan and
raw logs. Password and Security have no second fields here. CurrentFinancialAccount
is an alternative tag with no money or logs; its session binding resolves the
existing SessionAccount. A bank permits at most one such tag. The world owner
validates canonical people, endpoint/account identity, credentials and account
lists before accepting these values.

[AccessLogBank](../../src/game/access_log.h) appends at the slot extent, preparing
independent visible and original copies before publication. Its value representation
retains holes, original-only slots, different visible/original values and each data pointer's
null versus allocated-empty distinction. A visible log requires an original.
This value owner does not choose editing or settlement policy; those live in
[Log Deleter](../content/logs.md#live-log-tools) and
[NPC bank transfer](../content/financial-world.md#npc-bank-transfer-candidates).

The standalone limits are 256 accounts per bank, 4096 log slots per account,
23-byte source, 127-byte actor and 32768-byte optional data values. Text must be
UTF-8 without embedded NUL; dates must be nonzero serial values. Account/log
restoration rejects malformed order, duplicate numbers, invalid values and
exceeded bounds. These are explicit C++ integrity limits, not recovered native
collection caps. World/reference and save-format validation remain separate.

[The focused value check](../../tests/financial_bank.cpp) compares all 5040
permutations of seven signed/zero/multiple-digit keys against a separate pointer
tree, tests cursor/order restoration and duplicate/capacity rollback, and checks
paired logs, holes, raw data and failure preservation. It exercises the internal
C++ mechanism on macOS. World/record and selected-provider checks below cover its
session integration. Account UI and live offers remain separate work.

## Financial world and records

[SessionFinancialWorld](../../src/game/session_state.h) binds these banks to
canonical computers and person IDs. [The financial owner](../../src/game/session_financial.cpp)
checks credentials, person-list order/current selection, ownership and live
references. FinancialAccountSummary reads owned money or the existing current
SessionAccount and derives the name from the canonical person/profile. It has
no caption parsing, implicit bank fallback or duplicate current money/log owner.
The original player's purchase logs remain in their existing representation.

The native raw owner string is adapted to a generated-person reference for
ordinary owned accounts and an explicit current-player reference tag. This
supports the recovered ordinary population and one existing player account;
additional player accounts, arbitrary free-form account owners and NPC remembered
bank codes remain separate work. Historical log payloads remain raw rather than
being treated as live account references or credential authority.

The [body-23 schema](../content/financial-world.md#financial-world-storage) stores optional
financial preparation independently from population/initialized facts, preserving
known-empty domains and unknown allocation cursors. Old bodies retain unknown;
decode does no generation, RNG, historical transaction replay or storage write.
Encoding validates complete references and uses the existing checksum, size bound
and two-slot publication. Financial facts participate in canonical world equality.
TYPE-8 public-host references require a declared financial bank, not a type/name
guess. This representation adds no serialized VM locals or provider-state schema.

[Record checks](../../tests/session_record.cpp) cover typed fields, canonical
references, current-account reads, raw log pairs, body-22 conversion and malformed
wire rejection. [Storage checks](../../tests/session_storage.cpp) include financial
facts in failed first save, partial-write/stale retry and restoration. The
[process driver](../../tests/session_storage.py) independently authors unknown,
empty and populated worlds, then compares complete saved bodies across process
loads/saves, failure/retry and read-only byte/mtime snapshots. These checks cover
storage integrity, not selected financial generation or playable banking.

## Standalone ownership and implementation gates

Use the [financial world contract](../content/financial-world.md) for canonical
accounts, records, transfer publication and the selected initialization policy.
The [mission plan](../MISSIONS_PLAN.md#implementation-sequence) tracks remaining
family gates. Decoding a saved world preserves known facts and unknown history
without replaying native startup, seeding accounts or consuming RNG.

Type-7 [completion and consequences](account-change-missions.md) distinguish
scoped NPC-to-NPC settlement as Player from general player-account robbery.
Its immediate priority money-transfer investigation must publish with the mail
outcome and cannot reuse the computer-breach factory.

## Default paid financial journey

The [financial scenario](../../tests/mission_journey.py) of
mission-journey-contract earns rank 5 through paid file work, starting with the
actual market purchase of Password Breaker. It waits for live generated Balance
and Loan offers, asks the Contact money/target questions, accepts their captured
terms and opens the assigned briefs. It uses the purchased password task against
each actual numeric customer record before Proceed grants account authority.
The bank page must display that account's owner, number, balance and loan while
preserving the player's separate Finance account.

The separate --financial-trace scenario earns the same prerequisites and accepts
a live generated TraceTransfer offer. It opens the source statement and reads the
newest visible outgoing transfer's bank and account. It uses IP Lookup if the
bank link is missing, then uses the purchased password task to enter that
receiver's account. The answer comes from the Account Name
control. The selected account/authority must match the statement; inspecting both
accounts preserves the financial domain and the player's money/logs. The raw log
never supplies the hidden receiver name. Reference-font rows remain single lines;
retail-asset inspection also checks the complete counterpart text fits the row.

Each mode submits a deliberately inaccurate answer through the composer and
deferred queue, observes the retry email and retains the assignment without
payment. The next reply uses the displayed value or receiver name. Assertions cover
full payment, the player payment log, Uplink difficulty score, zero Neuromancer delta, assignment/
offer removal, target hiding and unchanged owned financial facts. Finance, Status
and the employer's completion email present those committed outcomes.

An explicit save is reopened in a separate process. Its complete encoded record
must match before UI work; transient authority/tasks must be absent. The restored
Finance/Status/reply and numeric customer accounts are inspected again. The trace
scenario inspects the further retained assignment through its statement and receiver account. Later
generation can change a completed job's newest transfer, so completed trace jobs
are retained in record comparisons rather than reinterpreted as current trails.
The Python driver compares profile bytes and modification times around this inspection.
Completed bank links are revealed through Links before their bounced reconnection.
Real existing host links are supplied as discovered fixture data to build a long
bounce route; rank, funds, tools, objectives and account answers are not inserted.

This is local macOS acceptance of the default paid path. It does not execute
retail Uplink or establish physical-input, audible or native pixel/gameplay parity.

## Custom rules and saved recurrence

The same financial journey also runs with explicit test-pack replacements for
generation, financial claims and mail rewards. The custom generator uses a
30-minute cadence, prefers financial work once rank 5 is earned and pays 777.
Its claim rule requires the raw marker `verified é` alongside the displayed
account value or receiver name; an answer that the default accepts must instead
produce a retry.
Mail awards 17 extra credits and four extra Uplink points, retaining type-3's
zero Neuromancer delta. These fixture rules change the native defaults.
All bank login, tools, account pages, composer, queues and reward views use the
existing C++ mechanisms. Older fixture mail is deleted through its normal controls
when needed to keep the one-row notification strip clear of the toolbar.

Both default and custom journeys retain a further generated typed assignment in
the explicit save. Fresh-process checks compare the complete record before UI
work, including its account/mode/captured receiver, narrative references, money,
logs, RNG and queue.
Three controlled generation boundaries produce complete-record hashes, compared
against independently reopened sessions. The ordinary restored UI shows saved
account values, the employer's reward and the retained brief with catalog-only
replacement text, then accepts another live financial offer.

A second fresh process selects a 15-minute generator paying 888, a claim rule
requiring `reviewed é`, a 29-credit reward bonus and one extra Uplink point.
An erroring financial initializer proves known saved banks are not regenerated.
The old answer policy must now retry on the retained assignment; its next reply
must use the new predicate and reward policy. Finance, Status and the employer's
reply present those committed outcomes. Two further generated assignments show
the selected cadence/payment and their actual account objectives through the same
board, Contact and mission controls. Known facts and three controlled projections
are compared under this selection separately from the original provider set.

The Python driver snapshots profile bytes and modification times around both
fresh-process continuations, including the in-memory payment and recurring work.
`--inspect-only` repeats those phases on the saved profiles without replaying
earned prerequisites or paid setup. Optional `--retail macos PATH` supplies local
retail resources to the standalone renderer for those views, while rule resources
retain the synthetic mount used to create the projections. A different retail
password pool therefore cannot change the gameplay input during an asset-only
comparison. This does not execute the native program. These checks are separate from
native pixel, physical-input, audible or complete gameplay parity.
