# Computer records and permissions

[Content pack contracts](../CONTENT_PACKS.md)

### Criminal session opening

Full new-game preparation creates the criminal database early and adds the
registered Name/Convictions record during [Player registration](sessions.md#opening-player-registration)
after warm-up. Date-only openings and earlier provider sets prepare the
registered record with the database. Both paths use the selected registered
criminal record rule. Standalone starter/probe creation retains its own
complete-starter behavior.

A present canonical role suppresses the legacy Contact convictions export.
Known absence retains compatibility history preparation. Missing criminal facts
on an older world preserve known legacy history through the migration check.

Known criminal roles, banks, challenge levels and scores skip initialization,
including under changed world/record providers. Restored opening remains
structural until selected missing-fact preparation; it publishes disconnected
without tasks, grants or implicit storage writes. New publication saves the
complete candidate once. Provider/source errors discard preparation without
fallback or partial publication. Live authentication consumes the canonical role;
password success alone remains a partial identity until both challenges finish.
Criminal search/edit uses the controller below. Typed criminal offers use the
existing selected generator and deferred mail path.

### Canonical player criminal history

A present criminal role makes its canonical RecordBank the history authority.
SessionState::playerCriminalHistory resolves the first Name equal to the registered
handle and returns its raw Convictions field. A missing computer, record or field
is unknown; a present empty string stays known. Typed lookup preserves exact
saved Name bytes; native text-query sanitization is outside this API. It does not
inspect a fixed IP, raw database caption, account grant or cypher setup.
C++ copies the observation;
selected missions.contact owns eligibility and newline counting through its
existing known/value inputs. Default unknown-history handling is unsupported,
without a clean-history fallback.

Unknown or deliberately absent criminal roles retain the legacy player_convictions
observation. Supporting an absent database with independent legacy character
history is a standalone compatibility choice, not a native missing-database
success path. The carrier remains saved, but a present role ignores it and
Contact preparation never synchronizes it from the bank or initializes a missing
bank field. Missing mission terms can still be prepared independently.
Pure codec inspection and restored opening do not rewrite either owner.

[Native mapping and checks](../evidence/criminal-records.md#ms8e3c1-canonical-registered-history)
cover conflicting values, unknown versus empty data, live Contact, custom migration
and fresh-process no-write restoration. Automatic criminal-world activation and
the two-part login remain subsequent work. No Lua API, provider, catalog, runtime
contract or save-body version changes in this authority correction.

### Initialized-computer role storage

HESESS01 body 20 requires `state.initialized_world`. Null means that this
preparation is unknown. An object with exactly `roles` means prepared; roles is
an object mapping these stable identities to existing canonical computer addresses:
`gateway`, `internic`, `uplink-public`, `uplink-internal`, `uplink-test`,
`player-bank`. An empty roles object is prepared-empty; an omitted individual role
is known absent. This phase is independent of company/population/social generation.
Prepared-empty can coexist with an unknown company world. Nonempty roles require
canonical computers in company_world and never create or mark that world generated.

C++ rejects unknown role keys, wrong shapes/types, duplicate keys or addresses,
missing canonical references and aliases with academic/social/criminal database roles.
Only gateway can reference 127.0.0.1, and gateway must reference that local address.
A local canonical computer requires that reference. player-bank must reference the
existing SessionAccount bank address. Other remote addresses and all raw names,
owners, types, systems and record fields remain selected game data. A company
public_host may reference its own uplink-public role even when its TYPE is not 1.
No other TYPE-0 computer gains that exception merely from its type or raw name.

The map owns no credentials, banks, systems, files or financial data. Each address
retains its single SessionComputer/RecordBank; local physical files remain in
SessionGateway, with no localhost SessionHost file bank. Existing stable record
IDs, deleted-ID gaps, field order/bytes, flags and RNG survive unchanged. Storage
never creates a missing Created field or substitutes the restore date.

Bodies 1..19 decode preparation as unknown without Lua, resource reads, inference,
RNG or writes. The new field under an older body and a missing field under body 20
reject. Normal saves emit body 28 with the existing envelope/checksum; older
engines reject this version. Read-only probes expose only the preparation/role
references, without record/password payloads. No provider, VM host, catalog entry
or gameplay fingerprint changes in this storage-only checkpoint.

Selected initialization prepares these candidates through the API below.
Opening activation and authority/reset/UI-role publication are subsequent work.
Persistence alone does not enable initialized Proxy targets. [Native mapping and checks](../evidence/initialized-computers.md#ms8d3b2b1-role-storage).

### Company administrator storage

SessionCompany optionally owns `administrator`, a raw name independent of login
RecordBank names, mailbox identities and population references. An absent value
means an uncaptured administrator identity; a captured empty string remains known empty. Names
may repeat across companies or fail to resolve to a person, as native storage
permits. No account, population entry or default name is inferred.

Body 33 writes an engaged value as the optional `administrator` string in each
`company_world.companies` entry. Unknown values are omitted; explicit null also
decodes as unknown. Captured strings are UTF-8 without NUL and at most 127 bytes.
The byte bound follows the native 128-byte terminated buffer; UTF-8 is the
standalone storage boundary. Validation, slot publication and complete-world
comparison include the value. A changed name invalidates captured world authority.

Bodies 1..32 retain unknown administrator facts and reject the new key. Codec and
storage never run Lua, consume RNG, resolve a person, assign an administrator or
perform native replacement-on-load policy. Existing names, actor-cohort facts and
RNG survive changed-provider inspection and later saves without initialization.
Storage adds no script host or rule activation. Selected assignment and status
consequences are defined below; voice/parent authorization remains separate. See
[native identity and callers](../evidence/password-administration.md#company-administrator-identity).

SessionCompany also owns optional `managingDirector`, independently of the
administrator, mailbox and population. Body 44 stores a known value as
`managing_director` with the same UTF-8, NUL and 127-byte bounds. Empty, shared
and unresolved names are valid. Omission or null means unknown; bodies 1..43
leave it unknown and reject this key. Complete-world comparison includes it.
Decoding and slot inspection never choose a director or consume RNG.

### Selected company administrators

`hacker-elite:world.company-administrators` requires
company-administrators-v2 and behaviors-v1, API 1/Lua 5.5 and null state_schema.
It exports exactly `initialize() -> nil`. Base 0.221.0/runtime v210 uses
company_administrators.lua and retains director names in body 44. This adds no
export or English catalog entry.

[prepareCompanyAdministrators](../../src/game/company_administrators.h) returns
one private world/RNG candidate. Company, population, initialized, social,
criminal, financial, NPC and actor domains must be known. Incomplete prerequisite
domains remain unchanged without activation. When every company has a captured
administrator, the entire provider and its sources are skipped, including under
a changed or erroring replacement. Unknown historical directors alone do not
activate this phase. Known empty and unresolved names stay known.

The provider can capture only initially missing names, once per original company.
Those company indices retain the input declaration order and do not grow during
factory calls. Every company in the result must have a captured name, including
companies added by a selected factory. Every original company whose administrator
was initially unknown must also have a captured director in the result. Director
writes can fill only initially missing values, once per original company. Other
facts remain read-only apart from selected person creation. New raw names retain
the storage bound above and may be empty, shared or unresolved.

Invocation-only hosts reject module-load access, wrong indices and unknown
status reads. Person indices refer to the complete saved actor creation order,
including Player and mailbox people, and grow when a factory returns a new actor.
Names and comparisons resolve canonical owners; comparisons use raw byte order.
Player is untargetable, population flags come from each person, and mailbox flags
come from the company. Status comes from the existing NPC/mailbox facts.

| Host | Contract |
| --- | --- |
| `company_count() -> integer` | Number of companies in the input snapshot, at most 256. |
| `company_name(index: integer) -> string` | Original canonical company name. |
| `company_compare(left, right: integer) -> integer` | Raw-name order, normalized to -1, 0 or 1. |
| `administrator_known(index: integer) -> boolean` | Whether the input company has captured metadata. |
| `capture_administrator(index: integer, name: string) -> nil` | Capture one initially missing name. Known, repeated or foreign writes reject. |
| `managing_director_known(index: integer) -> boolean` | Whether the original company has a captured director. |
| `capture_managing_director(index: integer, name: string) -> nil` | Capture one initially missing director. Known, repeated or foreign writes reject. |
| `person_count() -> integer` | Current canonical actor count, bounded to 513. |
| `person_compare(left, right: integer) -> integer` | Canonical raw-name comparison. |
| `person_name(index: integer) -> string` | Canonical person, mailbox or PLAYER name. |
| `person_targetable(index: integer) -> boolean` | Captured targetability, with Player false. |
| `person_status_known(index: integer) -> boolean` | Status presence, separately from its value. |
| `person_status(index: integer) -> integer` | Captured signed status; unknown rejects. |
| `create_person_with(factory: string) -> integer` | Run the named factory for an ordinary person, merge its complete candidate and return its exact actor index. Requires `administrator-person-factory-v1`. |
| `random(low, high: integer) -> integer` | One staged session RNG draw over inclusive signed-32 bounds. |

The bundled policies select `world.person-factory`. Bare IDs resolve in Hacker
Elite. Qualified IDs can name a factory in Hacker Elite or the administrator
policy provider's pack. A factory must implement `person-factory-v1` and
`create(kind: string) -> integer`. Earlier providers receive `create_person()`,
which selects `world.person-factory`.

The default reconstructs company and complete-person tree preorder from captured
creation order. It retains targetable status-zero actors, makes one scaled draw
from the eligible list or uses the chosen factory directly when none qualify. A
factory changes the cohort for the next selection. Untargetable actors still participate in the
tree shape but do not require known status. The Lua implementation sorts raw
keys and reconstructs the same insertion tree using creation indices, avoiding
quadratic host comparisons within the bounded VM budget.

For each missing eligible company with an unknown director, default policy
captures the native boss selection first, then selects and captures its
administrator. Retaining the first result adds no draw or factory call. When a
director is already known, it is preserved and only the missing administrator is
selected. Government, Uplink and Player capture missing constructor values Unlisted
without a selection draw. Other captured names are never replaced here. Applying
this policy only to missing legacy metadata is an explicit
standalone migration; it does not replay native initial generation. Initialization
does not repair captured names. Restored opening uses the separate policy below.

Normal opening runs this phase after initial offers and existing NPC/actor
preparation, before Contact facts and the world schedule. The candidate includes
fallback names, people, devices, records, actor/NPC entries and RNG. Errors,
missing record roles requested by a factory, cancellation or limits reject the
whole preparation without a default fallback. Nested person creation retains its
ScriptFailure category across the Lua callback before parent diagnostic redaction.
Opening adds no inspection write;
new-world first save or explicit later save publishes the facts through existing
checked session publication. It grants no computer or voice authority.

[Native evidence](../evidence/password-administration.md#selected-administrator-preparation),
[default/custom scope and saved-state checks](../../tests/company_administrators.py),
[full opening and first-save checks](../../tests/financial_opening.py).

### Selected status and administrator replacement

`hacker-elite:world.company-admin-replacement` requires
company-admin-replacement-v1 and behaviors-v1, API 1/Lua 5.5 and null state_schema.
It exports exactly `replace(name: string, status: integer) -> nil` and
`repair() -> nil`. It shares company_administrators.lua and the selection helper
with the initializer above. The initializer's one-export replacement contract
remains valid. Base 0.205.0/runtime v199 adds this separate policy without changing
numeric semantics or the existing status/administrator wire fields. Body 38 is
unchanged.

[preparePersonStatus](../../src/game/company_administrators.h) accepts one canonical
SessionActorReference and a requested signed-32 status. It stages that status,
then invokes the selected replace export with the actor's canonical raw name and
the new value. The request can name Player, a population person or a company
mailbox person. Registered handles are not canonical PLAYER names. Explicit
mailbox status can replace unknown metadata; no prior status is inferred.
Legal events and selected campaign scenes supply their requested status to
the same transaction.
[Campaign Agent status](sessions.md#campaign-agent-status)

Status application requires known company/population/NPC/actor domains and all
company administrator names captured. Invalid references or incomplete canonical
facts reject the entire operation. Existing record domains are not prerequisites
for selecting an existing replacement. If a rule requests creation, the selected
person factory validates its own record prerequisites and resources at that point.
Failure retains the original status, names, people, records, naming pools and RNG.

The default replace export returns nil immediately for status zero, without
selection or RNG. Every nonzero value scans the original company-tree preorder
in reverse and replaces each exact administrator-name match through the shared
person selector. Government, Uplink and Player have no exclusion in this path.
The status is already visible to selection, so the changed nonzero actor is not
eligible. Empty eligible lists use the exact factory return directly; later
selections observe the new actor. No extra first-selection draw is introduced.
C++ invokes the selected rule even for zero or an unchanged requested status;
a custom provider may author different administrator consequences.

[prepareCompanyAdministratorRepair](../../src/game/company_administrators.h)
prepares only names and any selected factory/RNG effects. Incomplete canonical
facts or uncaptured names remain unchanged without activation. With complete
facts, repair always queries the current provider. The default scans companies
in reverse tree preorder, resolves each captured raw administrator name and
replaces it only when the resolved actor has nonzero status. Empty/unresolved
names and resolved status zero remain unchanged. A resolved unknown status
rejects instead of assuming zero. Untargetability does not suppress this status
check. Repair never changes existing actor status.

The common company/person observation, comparison, random and factory
hosts above retain their original scope. capture_administrator is absent in this
provider. Additional invocation-only hosts are:

| Host | Contract |
| --- | --- |
| `administrator_name(index: integer) -> string` | Current captured name for an original company index, including a prior write in this invocation. |
| `set_administrator(index: integer, name: string) -> nil` | Replace one original company's captured name once. Raw storage bounds apply; other company fields remain read-only. |
| `person_named(name: string) -> integer` | Exact canonical raw-name lookup over the current complete actor cohort. Unknown returns -1; Player resolves only as PLAYER. |

Module-load access, foreign/repeated writes, invalid raw strings, provider errors,
limits and cancellation reject the whole candidate. No status-write host is
exposed to replacement/repair scripts. New status facts can arise only from a
selected person-factory result. C++ does not run a base fallback after a custom
failure or force the default zero gate onto custom policy.

Restored opening runs repair after missing administrator preparation and before
Contact/schedule preparation. New-world opening does not run load repair. Both
paths retain existing session publication guards; inspection, preparation and
restored publication write no profile files. Explicit save persists accepted
repairs. Slot decoding/inspection runs no repair provider, including under a
changed/erroring selection. A live repair query may fail under that selection.
No NPC queue head, grant, reward, clock or legal-event decision is changed here.

[Native mapping](../evidence/password-administration.md#status-replacement-and-load-repair),
[default/custom and continuation checks](../../tests/company_admin_replacement.py),
[full-bound checks](../../tests/company_administrators.py),
[opening checks](../../tests/financial_opening.py).

### Password-only challenge storage

SessionComputer.passwordChallenge optionally owns a SessionPasswordChallenge,
independent of RecordBank account passwords, loginDifficulty, cypherDifficulty
and high-security completion levels. Body 30 accepts an optional computer field
`password_challenge`, either null or an object with exactly `password` and
`difficulty`. The password is UTF-8 without NUL, at most 63 bytes; empty is a
known empty secret. Difficulty preserves the full signed-32 value copied by the
native setter, including -1. This storage range does not admit a live tool action.
Omission/null is unknown; normal encoding omits unknown challenges. Bodies 1..29
reject this new field and decode without inventing challenge facts. Encoding,
decoding and storage inspection execute no Lua, consume no RNG and grant no access.

The field participates in complete-world comparison and checked slot publication.
Probes expose no raw password/challenge payload. Selected opening prepares missing
secrets through the initializer below. [Checked InterNIC authorization](authentication.md#password-only-authority)
publishes the password-specific access log. The [shared task](tasks.md#live-task-publication)
now targets raw challenges with scoped lifetime checks. Visible field routing and
InterNIC administration navigation remain unimplemented. Bank administration also
requires native voice/cypher child review. The value is independent of provider
state and the VM surface; the save version owns its wire schema.
[Native evidence and ownership](../evidence/password-administration.md).

### Selected initialized-computer candidates

`hacker-elite:world.initialized-computers` uses initialized-computers-v3,
behaviors-v1, API 1/Lua 5.5 and null state_schema. Its exports are
`initialize(new_world: boolean) -> nil`, `administration_cypher() -> integer` and
`password_challenges(count: integer) -> nil`.
The cypher query runs in a fresh VM without domain hosts and returns the nonnegative
signed-32 difficulty for a missing canonical Uplink Internal cypher. Default Lua
returns native 300. Opening prepares this metadata independently of initialized
world preparation, including when that phase is already known. Unknown/absent
roles and known difficulty skip activation. This preserves saved/custom values
without regenerating accounts, reading resources or consuming RNG. Cancellation,
invalid signatures/results and provider failures reject the candidate without
fallback or publication. No saved schema changes.

The [runtime inventory](../runtime-inventory.md) owns current selection counts and
identity. Runtime v186 defines the missing-password host scope and the v3 export
contract. Numeric patches and body 30 remain unchanged.

[prepareInitializedComputers](../../src/game/initialized_computers.cpp) validates and
copies captured session state, activates the selected provider through ContentSet,
and returns a complete checked candidate plus staged RNG. It never publishes,
saves or falls back after a provider failure. Known preparation, including an
empty role map, skips activation and source access even under a changed provider.
An observed cancellation rejects, including before a known-fact return. Module-time
host calls reject; each invocation receives only its scoped domain hosts.
Private script errors are suppressed at this owner. Limits are the selected
manifest's existing bounded VM/instruction/host-call budgets.

The base initializer allows 2,000,000 instructions, a 1 MiB heap and 65,536
host calls. The parser admits password resources up to 65,536 bytes. The host
call budget covers vacant-slot retries when many challenges are missing.
Startup feedback retains the VM's failure category and keeps script error
text private.

```text
has_world() -> boolean
agent_name(), agent_code(), bank_address() -> string
account_number() -> integer
date_part(part: string) -> integer
host_exists(address), has_computer(address), has_company(name: string) -> boolean
resource(key: string) -> string
random(minimum, maximum: integer), random31() -> integer
company(name, mailbox, public_host: string, type, size, growth, alignment: integer,
        mailbox_targetable: boolean) -> nil
computer(address, raw_name, company: string, type, trace_speed, trace_action,
         login_difficulty: integer, running, externally_open, targetable: boolean) -> nil
system(address: string, type, level: integer, enabled: boolean) -> nil
account(address, name, password: string, security: integer) -> nil
account_field(address, account_name, key, value: string) -> nil
role(role, address: string) -> nil
```

During the [services phase of a new opening](world.md#fixed-services-during-session-opening),
runtime v316 also supplies
`password_challenge(address, password: string, difficulty: integer) -> nil`.
The address must be a newly declared canonical computer bound to InterNIC or
the Player-bank role. Each computer can receive one challenge. The challenge
is separate from UserID difficulty and record-backed credentials.

Profile/account/date observations read the captured state. date_part admits year,
month, day, hour, minute and second using the existing game calendar. Exposing
these values supplies no clock mutation or inferred registration date. Host
existence reads captured physical hosts; company/computer existence includes
candidate declarations. company requires known company_world and adds a distinct
owner without replacing existing metadata. computer adds canonical metadata to an
existing physical host, never creates a physical host or file bank, and rejects a duplicate
canonical address or conflicting known targetability. It fills unknown
targetability with the declared boolean while retaining all other host data.

system/account/account_field can write only computers newly created in this
invocation. account_field locates a Password-bearing record by exact Name;
RecordBank field/identity bounds and final credential validation still apply.
Existing computer banks, IDs, credentials, flags, companies, files, finances,
missions and queue phases are preserved. role accepts only the six stored role
identities, once each, and can reference a later declaration; the complete
candidate must satisfy the role/storage constraints. Returning nil with no
roles explicitly prepares known absence. A custom empty rule need not create a
company world; declarations into an unknown company world reject.

resource uses the caller's synchronous mounted-data reader. Lua chooses every
relative data/ key, parses bytes and creates names/passwords. Absolute, traversal,
dot, empty, colon-containing and over-127-byte keys reject; at most eight distinct
keys of at most 65,536 bytes are cached for one invocation. C++ has no name/password
pool, retail path or fallback. random uses inclusive signed-32 bounds and staged
SessionRandom, drawing even for a fixed range. random31 draws 0..INT32_MAX.
There are no physical-file, financial, navigation or presentation hosts.

Default Lua requires a prepared company world. It preserves existing
Player/Government/Uplink companies and adds missing owners/service identities
with zero type/size/growth/alignment. It declares the supported Gateway, InterNIC,
Uplink public/Internal/test and player-bank roles in that order for existing
hosts, retaining any already canonical computers without writes or RNG. New
canonical fields, systems and accounts follow the recovered six-host table.
The Internal admin uses the complex-password draws from the selected Lua
wordlist. In the services phase, InterNIC draws its challenge before the Internal
admin and the Player bank draws its challenge after the Internal admin. The
full opening seeds the Player bank cursor before that challenge. The distinct
member and bank customer records are added during
[Player registration](sessions.md#opening-player-registration). The member
uses the registered name/password, Security 5, account number and final
long-date Created. The bank customer uses the decimal number as Name and
Account Number, the registered password and Security 3. Earlier initializers
add both records with the existing account. Older unknown creation dates
remain absent.

InterNIC and bank admin PasswordScreen secrets use the separate missing-challenge
preparation above; they remain independent of these record-backed accounts. InterNIC has no customer
UserID and retains login_difficulty zero. The bank customer UserID uses native difficulty 100; it
does not substitute for admin PasswordScreen difficulty 300. Neither canonical
field supplies the separate PasswordScreen secrets or InterNIC difficulty 70.
Raw names/owners, password resources, initial metadata, role declarations and
Created formatting are Lua policy. Display recipes remain the existing C++/catalog
owners; local files and customer finances retain their existing owners.

The supported declaration order appends fixed computers after existing ordinary/
population facts and consumes only included rule draws. This is deterministic
standalone generation, not full native startup/RNG parity. Session opening now
calls this initializer after the other world phases, with canonical authentication,
security/reset authority and C++ role routing enabled. Known phases remain unchanged
under selected-provider replacement. [Candidate evidence and checks](../evidence/initialized-computers.md#ms8d3b2b2-selected-initialized-candidates)
and [opening integration](authentication.md#initialized-opening-and-local-tool-routing) describe
the separate preparation and live-use boundaries.

#### Missing password challenge preparation

[preparePasswordChallenges](../../src/game/initialized_computers.cpp) captures an
ordered list of missing challenges on canonical public-service computers. A known
financial bank or initialized player-bank role supplies kind `bank`; a known
InterNIC role supplies kind `internic`. It never infers an InterNIC from its old
address or a bank from TYPE alone. Known challenge values, including empty, are
excluded. An empty cohort skips provider activation and resource access.

The selected password_challenges export receives the cohort size in a fresh VM.
Its only domain hosts are:

```text
password_kind(index: integer) -> string
password(index: integer, password: string, difficulty: integer) -> nil
resource(key: string) -> string
random(minimum, maximum: integer), random31() -> integer
```

Indices are zero-based in captured computer-vector order. The writer accepts
only this missing cohort and requires exactly one bounded challenge per index.
It cannot overwrite known secrets or edit accounts, roles, physical hosts, logs,
files, finance, schedules or navigation. Resource validation/caching and staged
RNG use the same bounds described above. Module-time hosts, duplicate/missing/
out-of-range writes, malformed values, wrong results and provider failure reject
without publication or fallback. An observed cancellation rejects, including a
known-fact return. Private payloads are suppressed; VM budget reasons survive.

Default Lua processes cohort indices in order. InterNIC draws one pool word and
uses difficulty 70. Banks use the existing complex-password draws and difficulty
300. The pool retains its final token, parses ASCII whitespace and is read once
per invocation. Each word draw samples the allocated extent in blocks of 100
and retries vacant slots. Empty or NUL-containing pools and discarded words
longer than eight bytes fail. The checks prepare 255 challenges from a one-word
pool and from a 65,536-byte resource. [Body 53](sessions.md#saved-world-capacity) raises the
physical host/computer bound to 512; financial-bank collection limits are unchanged.
This missing-fact preparation runs after financial world preparation. It
skips challenges captured at birth. Existing known facts and RNG are
preserved when nothing is missing. Opening without the application's
world source leaves missing challenges unknown. Pure codec/storage inspection
never invokes this export. [Native mapping](../evidence/password-administration.md)
and [default/custom/opening checks](../../tests/password_challenges.py).

### Computer record banks

Body 15 replaces each computer's `accounts` array with `records`, an object
containing exactly `next_id` and ordered `entries`. Each entry has exactly `id`
and `fields`, an object mapping raw field keys to raw string values. IDs and the
next ID are uint64, nonzero; entry IDs are unique and less than next_id. Removal
never reuses an ID. All fields, order and the counter persist. A known computer
has one bank for both login and other data records, with no second credential
owner. File banks remain separate.

C++ RecordBank owns append, insertion before the first greater sort value, exact
case-sensitive field/value lookup, field replacement/creation, field removal and
record removal. It preserves duplicate data names and empty field values. It
never trims, folds case, sanitizes semicolons or evaluates a native query string.
Missing differs from present empty. A sorted insertion checks each encountered
sort field, preserves equal-value order and does not sort existing entries.
Failures preserve the bank and next ID.

Standalone integrity limits are 4,096 records per bank, 64 fields per record,
nonempty keys of at most 127 bytes and values of at most 32,768 bytes. Keys and
values must be UTF-8 without NUL. The session envelope still has a 4-MiB bound.
These limits and stable IDs are adaptations, not recovered population rules.

Existing account observations are a typed projection of records containing
Password. Those records must also contain Name and Security. Name and Password
have 127-byte and 63-byte limits. Security is canonical decimal text for a
nonnegative int32. At most 256 credential records may exist. TYPE-8 banks and
[stock market computers](authentication.md#stock-market-registration) permit
duplicate Names. The stock market also permits empty Name and Password fields.
Other computers require nonempty credentials and unique Names.
Other records may use the same Name without Password. Security
alone does not make a record an account. Invalid account-shaped records reject
session validation and authentication preparation. The frozen authentication
owner derives its query observations from its copied bank. Bank authority also
captures Name-only rows and Account Number fields. Changes outside checked
publication invalidate it through the world comparison.

Bodies 10..14 require their original accounts layout and convert it in order to
records with Name, Password and decimal Security, IDs 1..N and next_id N+1. Empty
accounts become an empty bank with next_id 1. Decode performs no generation,
Lua, RNG or writes. It establishes no academic-population completion marker.
Bodies 1..9 still leave company_world unknown. New records under an old body,
old accounts under body 15, duplicate/zero IDs, counters not above all IDs,
non-string fields and malformed account records reject.

This is a C++ storage mechanism. Lua still chooses world content and game
outcomes. Existing company-generation/account and authentication hosts retain
their signatures and observations. The [runtime inventory](../runtime-inventory.md)
owns the current selected rules and their contracts.
The selected academic candidate API below adds no live bank host, academic
edit UI or type-4 mission rule. Selected population preparation follows below.
See [native evidence and remaining work](../evidence/academic-records.md).

### Generated-person and service storage

Body 16 requires `state.population`, null for unknown or an object with exactly
`next_person_id`, `people` and `academic_host`. A known empty people list differs
from unknown. academic_host is null for no academic role or a nonempty address
of an existing canonical SessionComputer. The role is independent of a display
caption or fixed retail address. This storage slice supplies no role-driven UI.

Each ordered person entry has exactly:

```text
id: uint32
name, local_host, remote_host, phone: string
age, photo, voice: int32
targetable: boolean
agent: {handle: string} | null
ratings: {uplink, neuromancer, credit, uplink_score, neuromancer_score: int32 | null}
```

IDs are nonzero, unique and below nonzero uint32 next_person_id. Order, retired
ID gaps and the counter persist; decoding never fills gaps or resets an exhausted
counter. The C++ population producer allocates monotonically and
rejects exhaustion. Raw names are nonempty UTF-8/NUL-free, unique in this generated
cohort and at most 127 bytes. PLAYER is reserved for the existing player owner.
All three address fields must reference existing SessionHosts; local and remote
may differ, and a phone identifier is not parsed as an IPv4 address. The existing
host bounds provide their 23-byte UTF-8/NUL limits. A known agent has a nonempty
UTF-8/NUL-free handle of at most 63 bytes. Aliases are facts, not stable IDs; C++
does not require distinct handles. Null agent denotes an ordinary generated
person, without inventing an alias or rank during decoding. Selected creation
now captures constructor ratings through
[world.actor-ratings](npc.md#selected-construction-and-missing-rating-history).
Body 41 uses the
[canonical rating owner](npc.md#canonical-non-player-ratings); older retained
agent ranks move structurally without deriving raw scores.

Standalone integrity bounds are 256 generated people, age 0..150 and nonnegative
photo, voice and agent rank within int32. These are supported storage limits,
not recovered qualification, lifespan or picture-selection rules. Lua must supply
population counts, names/resources, ages, indices, ranks and targetability. C++
contains no person generator. The registered player's profile/ratings and the
employer-mail adapters retain their existing owners. Population entries do not
create a second player or duplicate canonical credentials.

Company mailbox/public_host fields keep their existing wire keys. Body 16 allows
either to be empty for known absence; no dummy host or recipient is generated.
Present services retain uniqueness/reference checks. The existing company-world-v1
API still requires both services, with unchanged default/custom behavior. A
selected population API below declares personal owners. Storage itself adds no
provider or persistent Lua state.

Bodies 1..15 decode population as unknown without generation, RNG or writes.
Their company-service requirements remain unchanged. New population fields under
an older version, absent body-16 population, invalid IDs/counters/types, broken
host/academic references and malformed agent facts reject. The normal envelope
still has its 4-MiB bound. Mail transport omits absent company mailboxes and keeps
canonical employer routing; it does not activate personal-human mail delivery.
Checked world/mail publication includes population in its captured record, so a
changed person cannot be overwritten by an older prepared candidate.

Opening prepares missing person/host facts and selected academic records through
the population API below. No academic edit screen, type-4 mission or NPC simulation is enabled.
See [native references and limits](../evidence/academic-records.md#ms8c2b1-person-and-owner-storage).

### Social-security role storage

Body 18 requires `state.social_security`, either null for not yet prepared or
an object containing exactly `host`. An object with host=null means preparation
deliberately supplied no database. A nonempty host identifies an existing
canonical SessionComputer by address. It must differ from a known academic role,
so connected controller selection remains unambiguous. These are standalone
reference/integrity rules; the codec imposes no retail name, address, owner,
computer type, status vocabulary or record-generation policy.

C++ SessionSocialSecurity stores that fact independently of SessionPopulation.
Adding a social database later must not require regenerating known people or
academic fields. Accounts and personal data remain in the referenced computer's
single RecordBank, with its existing stable IDs/order/counter, field bytes and
security state. No bank, credentials or provider state is duplicated in the role.
Known absence remains distinct from unknown through inspection and explicit saves.

Bodies 1..17 retain unknown social preparation without examining raw computer
names or generating records. The new field under an older body, a missing field
in body 18, wrong object/key/value types, unknown or localhost-only references,
an academic-role alias and extra keys reject. Decoding runs no Lua, reads no
resources and writes nothing. Normal saves write body 20 under the unchanged
HESESS01 envelope/checksum; older engines reject that body version.

The read-only session/storage probes expose social_security with the same three
states and no record/password payload. This storage slice does not connect a
world initializer, create a social computer or enable edit/mission UI. Base
0.153.0/runtime v147, the 31 providers/62 exports, English messages, numeric
patches and resolved gameplay identity remain unchanged. See
[the storage checks](../evidence/social-security.md#ms8d2b1-social-role-storage).

### Selected academic record generation

`hacker-elite:records.academic` uses academic-record-v1, behaviors-v1,
API 1/Lua 5.5 and null state_schema. It first shipped in base 0.146.0/runtime v141
with two nil-returning exports:

```text
generate(name: string, age: integer) -> nil
registered(name: string) -> nil
```

[AcademicRecordRule](../../src/game/academic_record.h) takes the captured person name
and a nonzero uint32 session RNG seed. generate also requires age 0..150. Names
are nonempty UTF-8, NUL-free and at most 127 bytes. These are standalone input
bounds. Invalid caller input does not retire a healthy rule. Each query activates
a fresh selected instance through ContentSet::activate. There is no default
fallback after a provider error, malformed candidate, budget or cancellation.
Failure retires the owner and returns no record/RNG candidate.

The hosts are scoped to the export, with no module-time access:

```text
field(key: string, value: string) -> nil
random(minimum, maximum: integer) -> integer
random31() -> integer
```

field declares one distinct key/value pair; repeated keys reject. The completed
record must contain exactly the captured Name value. C++ validates RecordBank
field bounds, UTF-8 and identity, without requiring IQ/College/University/Other
or imposing native qualification rules on a replacement. Empty values and
custom fields remain legal. random uses inclusive signed-32 bounds and the
staged session RNG; a fixed range consumes a draw. random31 draws 0..INT32_MAX.
The existing eleven binary80/binary32 math hosts are also available, with
invocation-local handles and unchanged numeric semantics. The default limit is
1 MiB heap, 100,000 instructions and 2,048 host calls.

Success returns AcademicRecordCandidate with owned fields and final randomSeed.
It does not insert into a bank, mutate a session, allocate a durable ID or save.
[Population preparation](#new-session-record-opening) stages these fields and
RNG with the host, person and other records before publication. Reopening
retains the saved fields and RNG. The save carries no Lua heap or provider state.

The default generate retains the recovered ability draw, age/ability gates,
subject selection without replacement, grade truncation/clamp, degree class,
professional qualification, raw spacing and conditional draw order. Count and
choice draws use the native scale. A zero bound consumes a draw and returns -1.
The registered export emits the fixed native registration record without RNG. The raw
qualification values are game record data used by mission predicates, separate
from catalog-owned screen labels. A custom provider may change qualification
content, criteria and random consumption while preserving the input identity.
C++ contains no second qualification generator. Default numeric checks and
custom replacement checks are separate; see [the evidence](../evidence/academic-records.md#ms8c2a-selected-record-rules).

### Selected social-security record generation

`hacker-elite:records.social-security` uses social-security-record-v1,
behaviors-v1, API 1/Lua 5.5 and null state_schema. Base 0.153.0/runtime v147 add
this provider for 31 modules/behaviors and 62 exports, with unchanged numeric
patches and English catalog. The independent social-role storage uses body 18.
Its exports are:

```text
generate(name: string, age: integer) -> nil
registered(name: string) -> nil
```

[SocialSecurityRecordRule](../../src/game/social_security_record.h) accepts a captured
name, age 0..150 for generate and a nonzero uint32 session RNG seed. Names use the
same nonempty UTF-8/NUL-free 127-byte limit as academic records. Invalid caller
inputs do not retire a healthy owner. Every query activates the selected target
through ContentSet::activate with a fresh VM and requires an explicit nil return.
There is no fallback after a provider, contract, budget or cancellation failure.

The domain hosts, available only during the export, are:

```text
field(key: string, value: string) -> nil
random(minimum, maximum: integer) -> integer
```

field declares a distinct key/value pair. C++ requires exactly the captured Name
value and applies RecordBank's field count, UTF-8/NUL and key/value bounds. It
does not require the other default fields or validate dates, social numbers or
status vocabularies. Empty values and additional fields remain legal. random
uses inclusive signed-32 bounds and the staged session RNG, consuming a draw
even for a fixed range. random31, extended math, resource, bank and UI hosts are
not exposed. Common host.debug retains its usual contract. Default limits are
1 MiB heap, 100,000 instructions and 128 host calls.

The default Lua provider emits the five recovered fields. It scales one portable
31-bit draw each for month, day, social number, marital status and personal status,
in Linux order. It uses the fixed 2010-minus-age birth year and raw legacy status
spellings, and permits nine-digit social numbers. The registered export emits the
fixed registration values without RNG.
[Native bounds and order](../evidence/session-start-date.md#social-security-birth-dates)
Replacement scripts may change values, pools, date rules and draw consumption.
All of these choices live in Lua, independently of catalog-owned screen text.

Success returns SocialSecurityRecordCandidate with owned fields and final
randomSeed. [PersonRecordRule](../../src/game/person_record.h) shares the name-bound
validation, fresh export and failure/cancellation mechanism with AcademicRecordRule;
the academic API and its numeric hosts are unchanged. Neither owner inserts a
bank record, allocates a durable ID, mutates a session or saves. The selected
[social preparation owner](#selected-social-world-preparation) now stages these
fields/RNG with the canonical role and the rest of world preparation. Proxy work,
record screens and generated social missions remain separate. See
[native evidence and checks](../evidence/social-security.md#ms8d2a-selected-record-rules).

### Selected criminal-record generation

`hacker-elite:records.criminal` uses criminal-record-v1, behaviors-v1,
API 1/Lua 5.5 and null state_schema. Base 0.164.0/runtime v157 adds this provider
and the rating input to the shared person-record mechanism. It exposes exactly:

| Export | Arguments | Result |
| --- | --- | --- |
| generate | name: string, age: integer, uplink_rating: integer | nil |
| registered | name: string | nil |

[CriminalRecordRule](../../src/game/criminal_record.h) transports one captured name,
age 0..150, nonnegative signed-32 Uplink rating and a nonzero session RNG seed.
The caller supplies zero for the native ordinary-person rating. C++ treats these
as inputs; selected Lua decides their effect. The C++ result is owned fields plus
the final RNG seed. It does not allocate a durable record ID, insert into a bank,
prepare a criminal role, mutate a session or save. World insertion remains a later slice.

Each operation activates the selected provider through ContentSet::activate with
a fresh VM. Hosts are field(key,value), inclusive signed-32 random(low,high),
random31() and the same eleven extended-math bindings as academic records.
Field/RNG declarations require the active export; module-time calls reject.
C++ requires the exact captured Name, distinct field keys and RecordBank's
UTF-8/NUL/count/key/value limits. Convictions is optional for custom candidates;
C++ imposes no conviction strings, table, probability or count policy. No resource,
bank, credentials, clock or UI host is exposed. Limits are 1 MiB heap, 100,000
instructions and 2,048 host calls, plus the existing numeric-node bound.

The default follows [the native record contract](../evidence/criminal-records.md#records).
Rating zero uses the 20% ordinary gate and an age-based attempt count. Nonzero
rating uses the 40% agent gate and a rating-based count. Both gates and their
conditional attempt counts use scaled draws. Each conviction attempt consumes
twelve normal draws,
including IDs 4..7 that append nothing. Successful rows retain trailing newlines;
no rows produce exact None. Raw lists, legacy spellings and all decisions live
in Lua. Rating plus its extra draw wraps as native signed 32-bit before the
positive-count guard. A very large positive count can exceed invocation budgets;
it fails without a candidate rather than silently truncating the list. registered
emits the supplied Name and Convictions=None without RNG. Replacements may change
both exports and lists.

Invalid features/signatures/schema, provider errors, invalid fields/RNG, budgets
or cancellation reject the candidate and retire a failed invocation owner. No
fallback is called. Invalid caller age/rating/name/seed rejects before invocation.
Academic/social signatures and behavior remain unchanged; all share candidate
validation and fresh-VM lifetime. There is no persisted provider state, new save
field or catalog message. Body 20 and the 1352-message shipped catalog remain
unchanged. The base has 36 Lua providers/scripts, 72 exports and 38 runtime pack
files including manifest/catalog. [Mapping and checks](../evidence/criminal-records.md#ms8e2-selected-criminal-record-rules)
keep this candidate API separate from criminal access/editing and offer generation.

### Criminal edit rules and publication

hacker-elite:records.criminal-edit requires criminal-edit-v1,
behaviors-v1 and null state_schema. Its exports are:

```text
can_edit(security: integer) -> boolean
change(action: string, security: integer, proxy_running: boolean,
       history_known: boolean, history: string, conviction: string) -> nil
```

CriminalEditRule activates a fresh selected VM for every call. can_edit is a pure
permission query without domain hosts. change accepts add or clear and exposes
only publish(outcome: string, write_history: boolean, history: string) -> nil.
Exactly one candidate is required. Outcomes are allowed, access-denied or
proxy-denied. A false write flag requires empty output bytes and preserves an
absent or existing field. Denied outcomes cannot carry writes. Module-time
publication, wrong signatures/results, malformed candidates, errors, budgets and
observed cancellation reject without fallback. Failure retires the rule object;
VM locals are never retained between queries. No bank, credentials, UI, RNG or
clock is exposed. The default limits are 256 KiB heap, 1,000,000 instructions
and 32 host calls. Input/output text retains raw external bytes, excluding NUL,
within RecordBank's 32 KiB value bound.

Default Lua permits editing below security 3 and denies changes while a Proxy
is running. Proxy observation comes from the current selected security description:
an enabled, non-bypassed type-1 system. Add replaces history containing exact,
case-sensitive None anywhere; otherwise it appends LF and the input. Empty input
is accepted. Add leaves a missing history field absent. Clear writes exact None,
including when the field was missing. A byte comparison preserves this literal
substring rule in the restricted VM. Custom providers may change permission,
Proxy, replacement, append and missing-field outcomes through the same API.

GameSession binds a command to its canonical criminal role/current route, a full
principal and the existing selected records.read permission. Data records must
have Name and no Password, an explicit integrity boundary protecting credential
records. prepareCriminalEdit captures owned before/after worlds and applies only
the selected optional Convictions write in the copied bank. It preserves IDs,
order/counter, other fields, compatibility history, credentials, date/RNG and
score. The canonical registered-history projection observes accepted edits.

commitCriminalEdit rechecks owner/registry/session/access/security identity,
cancellation, active full principal and the complete captured world by value.
Only storage generation is ignored. It swaps the validated bank without Lua,
allocation, extra RNG or storage writes, retaining live generation. Denied,
foreign, moved, consumed, reset, disconnected or stale commands cannot publish.
Known edits reopen under a changed provider without invoking this rule or
restoring grants. Record/body and provider-state schemas are unchanged.

C++ owns search navigation/timing, selection, input clearing, refresh and dialogs.
An accepted Add clears input even when no field was written; Clear does not clear
input. Native success has no extra modal. These are controller responsibilities,
not rule hosts. The controller below presents these operations; ordinary offers
use missions.generate.
[Native contract](../evidence/criminal-records.md#search-and-mutations).

### Criminal record presentation

The [pack view](../../packs/hacker-elite/src/ui/screens/criminal_records.lua)
lays out the query and result forms, selects captions and portraits, and maps
actions to checked requests. Cancel, Done or an unconsumed Escape returns to the
[pack menu](software.md#criminal-entry-presentation). The
[shared remote host](../../src/app/remote_view.cpp) manages focused input, page
transitions and reload. Its [record adapter](../../src/app/remote_record_form.cpp)
owns the captured bank and validates the publication of edits and arrest orders.
The [pack route selector](../../packs/hacker-elite/src/app/desktop/remote_records_route.lua)
receives the connected site and any operation requested by its menu. It selects
the registered record route. The bundled Criminal, Academic and Social Security
routes use their corresponding editable collections. Bank and company menus use
`records.read` by default. C++ checks Read Records permission and verifies that
the data source belongs to the current connection. The Criminal view
selects the scan cursor and requests the transition from search to results.
The [record presentation policy](../../packs/hacker-elite/src/ui/records/presentation.lua)
selects which controls receive new values. The host runs `handle(collection)`
when preparing the result page. `show_name(known, unknown)` and, for person
editors, `show_editors(known, unknown)` choose which parts refresh when a
population match is present or absent. Criminal layouts use
`show_history(label)` to select the history control. The handler returns
`record`. The view selects photo assets through its existing picture action.
Press F5 during development to recompose the active form with the displayed
record, draft and focus intact. Catalog-only changes retain gameplay identity.

The scan passes the current ordinal, record count and query to the view.
`record_name(ordinal)` reads one Name from the captured bank using a one-based
ordinal. Zero represents no selection. `select_record(ordinal, scanning)`
returns the next mutation cursor and whether to keep scanning. A zero result
ends the scan. The default view excludes the three built-in account names.
The adapter resolves each accepted ordinal to the corresponding record ID in
the captured bank before preparing an edit or arrest.

The scan clock starts at zero. The default view requests a 101 ms interval
and shows one record per admitted presentation update, even during game pause.
The view compares names using ASCII case folding. A nonmatch
advances the mutation cursor while retaining the shown record; Add/Clear use
that cursor. No catch-up loop exists. The integer frame-clock bridge rejects
negative signed-wrap intervals; it is not an equivalence claim for every native
fractional-clock value. Query capture is bounded to 127 bytes at a grapheme
boundary. Missing Convictions retains its prior caption; an unknown person
still shows Name and photo0. Name stays on one clipped line; history wraps and
clips vertically within its permanent border. Authored Unicode uses the measured
fallback renderer inside these bounds.

An edit first prepares the selected bank candidate, formatted name/history,
photo, glyphs and optional cleared input. Original control registrations,
connection/principal, captured bank, cursor, frame and input proofs must remain
current before checked publication. Accepted Add clears input, including a
missing-field no-op; Clear retains input. Success adds no modal. Proxy/permission
denial retains the bank and draft. Preparation failure or stale/retired controls
cannot publish either. Page navigation reveals hidden task windows before later
task work. Restore rebuilds disconnected without grants, tasks, search or draft;
saved history appears after a new connection/search.

[The remote form check](../../tests/criminal_record_page.py) covers default/custom
policy and captions, actual Proxy work, preflight rollback, hidden/retired views,
clipping pixels, pack-only layout reload and separate-process saved captions.
Its entry fixture locks cypher cells through the existing C++ mechanism; the
separate purchased-Decypher check owns that tool's full entry workflow.

### Authorise Arrest

The criminal record result shows Authorise Arrest when the selected
`hacker-elite:records.criminal-arrest` behavior permits it. The default
requires security below 3. Clicking acts on the current mutation cursor. A
running Proxy blocks the request. Without a Convictions field or with fewer
than two line breaks or no literal `parole` or `Parole` substring, the request
is denied. The record and schedule are unchanged on refusal.

The behavior requires `criminal-arrest-v1` and a null state schema.
`visible(security)` returns a boolean. `authorise(security, proxy, has_history,
history)` returns `allowed`, `denied` or `proxy-denied`. With
`criminal-arrest-scheduling-v2`, `authorise` calls `host.arrest(delay, reason_key)`
to capture the current record subject and an authorized catalog reason. It
receives a handle for `host.schedule(handle)` and `host.warning(handle, delay)`.
The host stages each event in call order. Both delays are relative game seconds,
and the warning must be due before the arrest. Acceptance requires one arrest
and one linked warning. A refusal stages neither. Earlier providers retain
`host.schedule(arrest_delay, warning_delay)` with the bundled parole reason.
C++ validates the schedule and active connection, then publishes after
preparing the confirmation dialog. For the
`arrest-allowed` feedback action the view can read the queued month with
`host.date_month()` and choose a date recipe with
`host.date_text(key, month_key)`. A catalog month key supplies `month_name`
and `second`. An empty month key supplies numeric `month`. Both supply
`year`, `day`, `hour` and `minute`. The dialog receives the result as
`scheduled`. Older views that omit the call receive the long calendar date.
An invalid recipe leaves the event queue unchanged.

The default inserts the arrest first at +180 minutes and its warning second
at +178.
Both use the existing saved legal-event format. The warning is consumed
without a visible message. When the arrest becomes due, the
[legal event dispatcher](security.md#pending-person-legal-publication) updates
the actor's status and publishes the news item.
[Native behavior](../evidence/criminal-records.md#authorise-arrest).

### Bank administration records

View All Accounts opens the [shared record browser](#record-browser-view)
from bank administration.
The existing selected world.authentication permission records.read defaults to
security <=10 on banks. C++ additionally requires the complete bank-administration
scope: customer logins and password/voice/cypher children cannot read or commit
records even when their numeric level would pass the selected permission.

`hacker-elite:records.bank-access` requires bank-record-access-v1 and
behaviors-v1, with null state_schema. Its only export is
`permits(operation: string, security: integer, proxy_running: boolean) -> string`.
The bank caller supplies commit, a nonnegative signed-32 security level and the
live Proxy observation (type 1, enabled, not bypassed). Results are allowed,
access-denied or proxy-denied. Default Lua rejects a running Proxy and otherwise
allows Commit, independently of the security value. Other operations deny.
Each query uses ContentSet::activate without hosts, RNG, clock or UI access.
The limits are 256 KiB heap, 4,096 instructions and eight host calls. Invalid
features/signatures/results, errors, cancellation and budgets reject without
fallback. A replacement can deny a native-allowed Commit or permit it through Proxy;
it cannot make these controls editable or supply administration authority.

[GameSession](../../src/game/host_records.cpp) captures an owned HostRecordView
from the inherited RecordBank ordinal, separately from financial-account tree
order and stable RecordId. Name displays the financial owner only when the same
record's canonical Account Number resolves in the connected bank; otherwise the
raw value remains. The view retains its original stored fields privately for
stale-display checks. Native fields have no editable registration. Each row's
height uses the original value's newline count, including a projected Name.
Values wrap and clip inside solid Background cells with TextBorder on hover or
press; navigation controls remain above the cells. Prev/Next stop at the ends,
Close returns to the administration menu, and Enter/Escape have no page action.
No timer polls or rewrites displayed fields.

Display order follows the [saved-field decision](../adr/0001-links-and-records-publication.md#saved-record-field-order).
Stored records, IDs, fields and ordinal order stay unchanged.
Known labels and controls use remote.bank-records catalog IDs; protocol keys
remain independent of those captions. Extra field keys display as literal data.

prepareHostRecords composes the selected records access-log event before Desktop
preflights the page. prepareHostRecordCommit accepts only a session-created display,
queries the selected permission, verifies its ID/ordinal/original fields and copies
the captured displayed values into one private record. It composes record_commit
with that mutation. Missing records reject without a write; native asserts after
its Proxy check. Both commands retain the complete world, gameplay selection,
session/access/security epochs, task registry and cancellation for publication.
commitHostRecords swaps validated record/log banks and the authentication capture
together. Failure or stale authority preserves the accepted world and controls.
An allowed no-op Commit still writes its evidence. Browse/Close do not log.

The [access-log contract](logs.md#selected-access-log-writes) owns both event APIs
and their strings. No financial owner, balance, loan, account log, principal,
security grant, RNG or clock is changed by Commit. Accepted Name rewrites and
paired logs use existing save fields. Restore creates no transient page or grant.
[Native findings and checks](../evidence/bank-records.md) describe the bank route.

### Record browser view

For bank administration and ordinary companies, the [game entry](runtime.md#game-entry)
routes `records.read` to [host-records](../../packs/hacker-elite/src/ui/screens/host_records.lua)
with `host.snapshot("record")`. The [adapter](../../src/app/remote_rows.cpp)
retains one session-created record. Opening prepares the access log once.
F5 keeps the displayed values and ordinal, including the original values
needed for a stale Commit check. A failed composition preserves the old controls.

- `open()` returns the form state. `handle(state, action, running, ordinal, total)`
  may issue `browse` with a zero-based decimal ordinal, `commit` or `close`.
  The latter two require an empty argument. Commit accepts no field data.
- `compose(state, address, initial, fields, selected, changed, title, company, ordinal, total)`
  returns `form`. Each new selection gets a fresh layout. An empty bank has
  zero fields and zero records. `company` distinguishes company and bank headings.
- Field indices run from one to `fields` in saved map order.
  `host.value(i, "key", 0)` returns the protocol key, `host.number(i, "lines")`
  counts lines in the stored value and `host.cell(i, formatKey)` returns a
  text reference formatted with the displayed `value`. The screen chooses
  [field order](../adr/0001-links-and-records-publication.md#saved-record-field-order),
  labels and cell bounds. Register `host.feedback(reason, titleKey, bodyKey)`
  for both `proxy` and `access` refusals.

### Company host records

The authenticated type-2 Internal Services menu opens the shared
[record browser](#record-browser-view) through `records.read`. The title uses
`remote.company.title`, the subtitle uses `remote.company.records.subtitle`,
and Close returns to company menu page
1 with the same connection and grant. Prev/Next browse the connected host's
canonical record bank. Company names and values come from the stored fields.
The bank-only financial-owner projection does not apply.

`hacker-elite:records.company-access` uses the stateless
`bank-record-access-v1` Commit API above with its own replacement target.
The default denies Commit when the host Proxy is running. Record fields are
noneditable, so an allowed default company Commit preserves their values
and publishes the corresponding paired record log through the existing
`world.access-logs` rule. Entering Records publishes its paired access event.
Browse and Close have no record or access-log effect. Publication shares the
bank browser's world, selection, access and security guards.
[Native evidence](../evidence/bank-records.md#company-record-screen) covers page
identity, field controls and access logs.

### Academic edit permissions and publication

`hacker-elite:records.academic-access` uses academic-access-v1,
behaviors-v1, API 1/Lua 5.5 and null state_schema. Its one export is
`permits(operation: string, security: integer, proxy_running: boolean) -> string`.
The operation is edit or commit. Results are allowed, access-denied or
proxy-denied, semantic outcomes for the C++ owner rather than display text.
[academicAccess](../../src/game/academic_access.h) activates through ContentSet for
each fresh query, exposing no domain hosts, bank, credentials, RNG or clock.
Limits are 256 KiB heap, 4,096 instructions and eight host calls. Invalid
signatures/features/results, errors, budgets and cancellation reject without
fallback; private script error text stays out of diagnostics.

Default Lua permits editing below security 3 and rejects commit while a Proxy is
running. Edit visibility and commit permission are separate queries: a Proxy
does not hide Commit. C++ observes Proxy in the live selected security description
as any type-1 system that is enabled and not bypassed. Canonical saved systems do
not store transient bypass flags. Lua decides the consequence. Separately,
world.authentication.permits allows records.read at security <=3 and logs.read
at <=1 for canonical type-0 computers. Those are native menu admission rules;
they do not create screens for other databases. A custom permission provider can
change edit and Proxy outcomes. Changing search/login admission uses the existing
world.authentication replacement, without adding an academic UI rule.

[GameSession](../../src/game/academic_edit.cpp) binds academic access to the current
canonical population.academic_host, connected route, accepted principal and
active gameplay selection.
academicEditAccess evaluates edit/commit policy only after the existing selected
records.read permission. prepareAcademicEdit takes one stable RecordId and an
AcademicQualifications value with college, university and other strings. The
record must exist, have Name and contain no Password field. That last constraint
protects credential records from this data-edit mechanism; it is an explicit
standalone integrity boundary. C++ changes only College, University and Other in
a copied bank, preserving Name, IQ, unknown fields, record IDs/order/counter,
credentials and unrelated world state. Missing qualification fields are added,
matching native ChangeField. Raw UTF-8/NUL/field bounds remain RecordBank's.

SessionAcademicEdit owns an outcome, complete preview and captured encoded world.
Preparation changes no live state and writes nothing. The controller must
preflight the outcome and presentation before commitAcademicEdit. Commit checks
owner, session/access and live-security epochs, cancellation, active login and the
complete captured world, then swaps one validated record bank without throwing.
Denied, foreign, moved, consumed, disconnected or stale edits cannot publish. A changed record,
replacement with the same name, bank, role, date or credentials invalidates an
older preparation. No time/RNG, payment, logs or mission consequence is invented.
Normal explicit save persists the accepted fields; read-only restore runs no
academic-access query and restores no transient authentication.

WorldAuthentication now compares company/computer metadata, security and the
projected Name/Password/Security accounts when checking its captured authority.
Outside TYPE-8 banks, noncredential data-record fields and IDs/counters do not
revoke login, tracing or password authority. Account projection changes and malformed credentials still
invalidate them. Whole-world transaction snapshots continue to include all data,
so this does not weaken stale effect/record-publication checks.

See [native academic edit rules](../evidence/academic-records.md#ms8c3a-academic-edit-kernel).

### Social-security edit permissions and publication

hacker-elite:records.social-security-access uses social-security-access-v1,
behaviors-v1, API 1/Lua 5.5, null state_schema and exactly
permits(operation: string, security: integer, proxy_running: boolean) -> string.
Operations edit/commit return allowed, access-denied or proxy-denied. The edit
query controls eligibility for Commit; it does not prevent local draft editing.
Default Lua allows security below 3 and rejects commit while any live type-1
system is enabled and not bypassed. A Proxy does not hide the Commit control.
Selected world.authentication still owns records.read menu admission separately.

[socialSecurityAccess](../../src/game/social_security_access.h) and academicAccess
share the fresh query mechanism in [recordEditAccess](../../src/game/record_edit_access.cpp).
Targets and providers remain independently replaceable. No domain hosts, bank,
credentials, RNG or clock are exposed. Limits are 256 KiB heap, 4096 instructions
and eight host calls. Invalid feature/schema/signature/result, error, exhaustion
or cancellation rejects without default fallback or private script error text.

[GameSession](../../src/game/social_security_edit.cpp) binds the operation to the
canonical social_security.host, connected route, accepted principal, selected
records.read permission and active gameplay selection. prepareSocialSecurityEdit
accepts a stable RecordId and SocialSecurityFields containing number, dateOfBirth,
maritalStatus and personalStatus. It changes only Social Security, D.O.B,
Marital Status and Personal Status in a copied bank. Missing fields are added.
Name, other fields/records, IDs/order/counter, credentials, time/RNG, finances and
missions remain unchanged. There is no numeric/date/status-vocabulary validation
or re-sorting; RecordBank's UTF-8/NUL and field bounds apply. A record needs Name
and must contain no Password field, preserving the existing credential boundary.

SessionSocialSecurityEdit owns the semantic outcome, complete preview, captured
record and session/access/live-security epochs. Presentation must preflight before
commitSocialSecurityEdit swaps the validated bank. Foreign, moved, consumed,
stale, denied, disconnected or cancelled commands reject. Data edits preserve the
canonical bank object and valid authentication/security authority. Explicit saves
retain fields under body 20; restore activates no access provider and restores no
transient grant. Academic edits now also bind live security and its epoch, so a
transient bypass is observed without adding it to saved canonical systems.

See [native Social Security edit rules](../evidence/social-security.md#ms8d4a-edit-permissions-and-checked-publication).

### Academic and Social Security record forms

The [Academic](../../packs/hacker-elite/src/ui/screens/academic_records.lua)
and [Social Security](../../packs/hacker-elite/src/ui/screens/social_security_records.lua)
views use the [shared record browser](../../packs/hacker-elite/src/ui/records/browser.lua)
for search, scan and navigation. Each view declares its fields, captions and
Commit action. The [shared remote host](../../src/app/remote_view.cpp) binds
the editor and accepts F5 layout reload with cursor, draft and focus retained.
Desktop identifies the saved `population.academic_host` role, including a custom
address. [RemoteComputerPage](../../src/app/remote_computer.cpp) handles the
welcome and UserID screens. The [pack menu](authentication.md#remote-computer-menus)
uses the computer name and routes Search Records and View Logs independently.
Search admission still uses selected world.authentication. View Logs uses the
[shared computer view](logs.md#remote-computer-logs) under its independent permission.

The search dialog captures at most 127 bytes at a whole grapheme boundary for
UTF-8 safety. It folds ASCII A..Z only and walks the existing bank order. Exact
Name values admin, readwrite and readonly are skipped, matching native search.
One record is presented only when elapsed presentation time is strictly over
100 ms; it stops on a case-insensitive exact match. Desktop retains a separate presentation tick for each database across screen
replacement. No time/RNG or qualifications are generated by entry.
No match retains the last shown captions and disables effective commit through
an absent current record. Unknown people select photo0 without replacing field
captions, preserving the recovered branch. Current record IDs follow the native
scan cursor, independently of rendered row indices.

The Academic qualification slots are `college`, `university` and `other`.
The Social Security slots are `number`, `date-of-birth`, `marital-status` and
`personal-status`. With `person-record-editor-bindings-v1`, a layout can call
`host.bind_editor(role, slot)` during record composition to give a slot a
different editor role. Each slot must have one control. Older layouts can
use the slot as the editor role. F5 retains drafts and focus by slot.
The fields accept transient edits even without Commit permission. The selected
rule supplies Commit visibility and the result of a checked request. The
[record adapter](../../src/app/remote_record_form.cpp) preflights the message
and draw before publishing the kernel's prepared bank.
A changed captured bank or invalidated access rejects the old form. Failed field,
photo, catalog, permission or modal preparation publishes no partial data and
uses the existing generic action-error presentation. Done and unfocused Escape
return to the menu without committing. Focused Escape clears the field first.

LoginInput adds a C++ TextArea style for these multiline values. It shares the
existing highlighted-field focus, Tab order, grapheme Backspace and IME owner.
Editing and commit remain available without resuming a paused game.
Return appends LF while a text area has focus; IME confirmation remains with
composition until committed text arrives. Raw CR/LF and UTF-8 values are retained,
wrapped and clipped to their field. Caption replacement validates all fields and
glyphs before publication. Single-line callers retain their control-character
rejection and submit behavior. A text area's border uses the native academic
highlighted details style; presentation/caret state is not persisted or scripted.

The English `remote.academic.*` and `remote.social-security.*` catalogs supply
screen text. Record captions, qualifications and identities come from the
captured bank. Academic uses multiline editors. Social Security uses boxed
single-line editors, where Return leaves the draft unchanged. Only accepted
field bytes survive save restore.
See the [Academic](../evidence/academic-records.md#ms8c3b-academic-screens)
and [Social Security](../evidence/social-security.md) evidence for native
behavior and standalone verification.

### Person naming pool storage

SessionState optionally owns SessionPersonNames independently of population
presence. It contains ordered whitespace-token text for forenames, surnames and
agent aliases. Each pool is UTF-8, NUL-free and at most 65,536 bytes. Empty text
means an exhausted pool; an absent value means the pools have not been captured.
Storage preserves whitespace, duplicate tokens and order without parsing,
normalizing or choosing resource paths.

Body 35 permits optional state.person_names, omitted or null when unknown.
A known object contains exactly the three string keys forenames, surnames and
aliases. Bodies 1..34 reject the new key and retain unknown pools. Encoding,
decoding and slot inspection run no Lua, consume no RNG and neither load names
nor create a person. All three pools participate in complete-world comparison.
There is no dependency on a known population or a resolved person name.

This is resource-derived game data, not serialized provider state. Persisting
consumption is a standalone adaptation for deterministic continuation after
reload. Native naming lists are global and absent from World::Save/Load.
Selected initial population captures these pools through the API below.
The selected factory below consumes these pools in an owned candidate.
[Native recovery](../evidence/academic-records.md#person-naming-pool-lifetime).

### Selected person and agent creation

`hacker-elite:world.person-factory` requires person-factory-v1 and
behaviors-v1, API 1/Lua 5.5, null state_schema and exactly
`create(kind: string) -> integer`. Kind is the protocol value person or agent.
This provider is selected separately from `world.population`.

[preparePersonCreation](../../src/game/world_population.h) requires captured company,
population, initialized, social, criminal, financial, NPC and actor domains. It
returns one new stable PersonId with its complete private SessionState candidate.
It publishes nothing, advances no clock and does not assign an administrator or
mission. The caller owns publication and live eligibility. A captured obituary
is retained unchanged; this pure mechanism does not decide terminal eligibility.

The provider must call world once, declare exactly one person of the requested
kind, capture that person's signed NPC status once, capture all naming pools once
and return that person's ID. C++ appends the canonical actor reference in creation
order and starts its links, codes and mission queue empty. Existing people,
player facts, actor order and NPC state remain intact. A custom factory can reuse
existing hosts and omit record domains; the default creates home and phone hosts
and populates all four domains. A new Agent retains its own [bank access codes](financial-world.md#selected-per-person-financial-records)
when its financial record provider selects that capability.

The factory retains the population resource/mask/RNG/numeric and creation hosts,
including person, agent, company, computer, account, system, bank and naming hosts.
Object controls can write only newly created computers. New computer LogBanks
are known empty. Company declarations cannot create mailbox actors. Additional
hosts are available only during the invocation after world:

| Host | Contract |
| --- | --- |
| `company_administrator(company, name: string) -> nil` | Capture the raw administrator once on a company created in this invocation. Existing companies reject. |
| `company_managing_director(company, name: string) -> nil` | Optionally capture a raw director once on a company created in this invocation. Existing companies reject. The default captures Unlisted; custom factories may leave the value unknown. |
| `person_status(person, status: integer) -> nil` | Capture status once for the new person only. Storage retains full signed 32-bit status. |
| `social_record(person: integer, sort: string) -> nil` | Run selected records.social-security for the new person and insert into the captured social role. |
| `criminal_record(person: integer, sort: string) -> nil` | Run selected records.criminal with the new person's age and agent rating and insert into the captured criminal role. |
| `academic_record(person: integer) -> nil` | Run selected records.academic and insert by Name into the captured academic role. |
| `financial_record(person: integer) -> nil` | Run selected records.financial with initial false and the current game date. The [record provider](financial-world.md#selected-per-person-financial-records) can select a bank in computer-name tree order and create a fallback bank when needed. |

Role setters and registered-player record hosts are absent. Missing roles reject
when requested; they do not create replacement databases. Record rules share
staged RNG in invocation order. Nested financial generation uses the same bounded
resource cache, preserving one source read per key. Errors, cancellation, budget
exhaustion, collisions, malformed references and wrong returned identity/kind
reject the entire candidate without fallback or input mutation.

The default uses scaled draws for the ordered name pools, portraits and voices.
It follows native name/device/age/photo/voice/rank draw order, including
two consumed names and aliases for agents. It sets status zero, preserves native
person targetability, captures Unlisted as the new personal company's administrator,
then generates Social, Criminal, Academic and Financial records in that order.
Social records insert at the first greater `Social Security` key. Existing rows
retain their relative order, including rows added earlier by registration.
Naming pool persistence, unique person names and finite world capacities
remain explicit standalone adaptations. A person name
collision rejects the birth. Raw computer names
retain the existing standalone 63-byte bound. This does not establish full native
world generation, cold-load naming behavior or live investigator/admin integration.
[Native evidence](../evidence/academic-records.md#dynamic-person-and-agent-creation),
[default/custom and restart checks](../../tests/person_factory.py).

### Selected academic population

`hacker-elite:world.population` uses world-population-v3, behaviors-v1,
API 1/Lua 5.5 and null state_schema. Its exports are
`initialize(registered_name: string) -> nil` for people/academic preparation and
`social_security(registered_name: string) -> nil` for the independent social domain
below. Base 0.198.0/runtime v192 retain 50 behaviors and 110 exports. Existing
world-population-v2 replacements remain valid with both exports and have no
naming hosts. The retired world-population-v1 requirement rejects. Numeric
patches and body 35 are unchanged.
The English catalog retains `hacker-elite:world.population.identity`, an
ICU message with the named string argument value. It displays Lua-authored raw
identity data without using a caption as that identity.

[preparePopulation](../../src/game/world_population.h) validates the input, requires
known company facts and appends only when population is unknown. A known empty
population skips activation and source reads. [New-session record opening](#new-session-record-opening)
can compose other record databases and person records during population. Restores
prepare missing population once, without rerunning initial offers or writing inspected files.
Explicit save persists the prepared facts; new-world publication saves them with
the existing first-save transaction. Pure decoding and tools without a dataset
source still leave missing population unknown.

The v3 provider must capture naming pools once during initialize. Its additional
hosts are available only after world(), during people initialization:

| Host | Contract |
| --- | --- |
| `naming_known() -> boolean` | Whether the input session has captured pools. |
| `naming_pool(kind: string) -> string` | Read a captured input pool. Kind is forenames, surnames or aliases; unknown pools and other kinds reject. |
| `capture_naming_pools(forenames, surnames, aliases: string) -> nil` | Capture all three resulting pools once in the candidate. The storage bounds above apply. |

These hosts are absent during social preparation and for v2 providers. Missing
or repeated capture, invalid strings, script errors, cancellation and limits
reject the whole candidate, including staged RNG. C++ supplies no naming policy
or default pool after a provider failure. A v2 provider preserves input pools
unchanged, including unknown state.

Base initialize tokenizes known pools without discarding their final token.
Unknown or exhausted pools load the Lua-selected naming resources with the
native final-token removal. It retains the existing draws, surname/alias
removals and initial cohort, then captures remaining tokens joined by newlines.
Known populations skip the entire provider even when their naming pools are
unknown; older saves do not silently refill them. Dynamic creation uses the separate
factory above.

All providers use ContentSet::activate with one copied session candidate. The
provider calls world once and returns explicit nil. The company-generation hosts
below are available with the same resource cache, mask, RNG, numeric operations
and bounds. Differences are explicit:

- company permits empty public/mailbox values for personal owners.
- computer name_id and owner_id each require one string argument value, supplied
  from raw_name and company respectively. The producer is world.population.
- system, account and bank can modify only computers created by this invocation.
  Existing companies, hosts, files and computer banks are read-only.

Additional hosts during initialize are:

```text
person(name: string, age: integer, local_host, remote_host, phone: string,
       photo, voice: integer, targetable: boolean) -> integer
agent(person_id: integer, handle: string, uplink_rating: integer) -> nil
academic(address: string) -> nil
academic_record(person_id: integer) -> nil
registered_record() -> nil
```

Person/agent construction now invokes selected world.actor-ratings through those
same hosts. Constructor facts and native rank-setter scores are staged before
record generation; no C++ threshold table or fallback initializes them.
[The constructor contract](npc.md#selected-construction-and-missing-rating-history)
also defines saved missing-history preparation and its limits.

person allocates a new stable C++ ID. agent adds facts once to a person created
by this invocation. academic selects one newly created canonical computer.
academic_record reads that person's canonical name/age and invokes the selected
records.academic.generate with the current staged RNG. registered_record uses
the captured registration handle and selected records.academic.registered.
Each inserts the returned fields before the first greater Name, preserving bank
IDs/order, then advances only the candidate RNG. Neither chooses qualifications
or supplies missing fields. The selected nested provider may replace all content.
The initialized bank may also contain account records; it is one canonical bank.

Conflicting identities, invalid references, exhausted IDs/budgets, provider errors
and cancellation reject the complete candidate, including nested records and RNG.
There is no partial publication or default fallback. Module-time hosts reject;
private script error text is absent from population failure diagnostics. Provider
limits are 4 MiB heap, 1,000,000 instructions and 32,768 host calls.

The default Lua provider selects fornames.txt, surnames.txt, agentaliases.txt and
wordlist.txt under data/. Lua owns parsing, final-token removal, surname/alias
consumption/reload, composed names and device suffixes. It declares a Government
public/internal pair, the International Academic Database with three login
accounts, 50 ordinary humans, 30 agents and two devices per human. The database
draws a simple word for admin, readwrite and readonly in that order, retrying
vacant wordlist slots. The provider invokes selected qualifications per person.
The full opening defers the registered
handle record to [Player registration](sessions.md#opening-player-registration).
The original standalone population phase adds 81 companies, 163 hosts/computers,
80 people and 84 academic bank records including accounts. Custom providers may choose other pools, paths,
counts, attributes, owners and academic locations, or declare an empty population.
C++ contains none of these names, paths or cohort constants.

The [native contract and checks](../evidence/academic-records.md#ms8c2b-selected-population)
cover the original academic preparation. The
[startup plan](../MISSIONS_PLAN.md#native-fidelity-gates) tracks the remaining
world order and warm-up.

### Selected social world preparation

[prepareSocialSecurity](../../src/game/world_population.h) invokes the same selected
world.population provider's social_security export only when the body-18 fact is
unknown. Missing preparation requires known company and population facts. Known
roles and known absence skip activation and source reads. The
[opening contract](#new-session-record-opening) can invoke it with an empty
people list. Older providers and missing saved domains can prepare it after
population. Tools without a world source leave the fact unknown. Restored
preparation writes nothing until explicit save; a new world uses the existing
first-save publication. A failed phase discards the whole opening candidate.

The common company/population creation, resource, RNG and numeric hosts remain
available. They can append companies/computers and modify only newly created
computers. Existing people, academic records, credentials, hosts and files are
read-only. A map is loaded/validated on the first land observation in this phase;
an empty or fixed-coordinate provider needs no map read. Additional hosts are:

```text
company_exists(name: string) -> boolean
person_count() -> integer
person_id(index: integer) -> integer
person_name(person_id: integer) -> string
person_age(person_id: integer) -> integer
social(address: string) -> nil
account_field(address, account_name, key, value: string) -> nil
social_record(person_id: integer, sort_field: string) -> nil
social_registered_record(sort_field: string) -> nil
```

Queries observe captured existing company/person facts. person_id uses a zero-based
index and returns the stable ID; name/age and record generation resolve that ID,
not an index or caption. social binds one newly created canonical computer. The
role is optional, so world() followed by nil explicitly prepares known absence.
account_field writes a raw field on an existing Password-bearing account with
that exact Name on a newly created computer. Personal records with the same Name
are not accounts. RecordBank bounds and final account validation still apply.

social_record invokes selected records.social-security.generate for the captured
person name/age and current staged RNG. social_registered_record invokes its
registered export for the registration handle. Both insert into the new social
bank before the first greater caller-selected sort field and then advance only
the candidate RNG. Missing sort fields reject; C++ supplies no native values or
fallback record. Person/agent/academic creation hosts are unavailable in this
phase, and the social hosts are unavailable during initialize. Module-time calls,
stale/foreign object references, errors, budget exhaustion and cancellation reject
the candidate. Existing world/population limits and private-error suppression apply.

The default Lua export creates no role if Government is absent, consuming no RNG
or source reads. Otherwise it chooses data/wordlist.txt, a valid map position,
the native social name/address, type 0, trace 15/action 5, login difficulty 120,
enabled level-1 Proxy/Monitor and admin/readwrite/readonly accounts at 1/2/4.
Each account draws a simple word with vacant-slot retries. The provider adds
each account's Social Security=-1 field, binds the protected role and generates
each captured person in saved order with Social Security sorting. The full
opening defers the Name-sorted Player record to registration. A standalone
80-person world adds one host/computer
and 84 bank records, with no company/person/academic replacement.

Custom replacements may choose other identities, sources, systems/accounts,
people/filters, sort keys and nested social record providers, including known
absence. These declarations and data remain Lua policy. C++ validates references,
identity/field integrity, ordering and atomic publication. No public sample pack,
catalog entry, saved field or provider-state schema is added by this API slice.

The [native mapping and default/custom checks](../evidence/social-security.md#ms8d2b2-selected-world-preparation)
cover preparation from a captured people list. A restored session preserves
known academic and social data.

### New-session record opening

When the selected `world.population` and `world.criminal` both declare
`record-opening-v1`, a new session with unknown population and record domains
can compose database creation inside the population initializer. A population
provider that declares `record-database-opening-v1` can call
`open_criminal_database() -> nil` and `open_social_security_database() -> nil`
once each. Each call uses the selected database provider and carries its RNG
into the next step. Finish both phases before binding the academic database
or declaring people. The default opens the criminal database first, then
Social Security, after Government and before [fixed services](world.md#fixed-services-during-session-opening).

Earlier population providers use `open_record_worlds() -> boolean` once for
the same sequence. When record opening is unavailable, the separate hosts
are absent and the combined host returns false.

After preparing both databases, the initializer calls
`opening_social_record(person_id: integer, sort_field: string) -> nil`
and `opening_criminal_record(person_id: integer, sort_field: string) -> nil`
once each for the latest person before declaring another. Each host uses the
selected record rule and carries forward its RNG. A database provider can
declare known absence, in which case its corresponding command consumes no
RNG or storage. The default generates each person's social, criminal,
academic and [financial records](financial-world.md#financial-session-opening)
in that order when all domains participate. A provider failure discards the
complete opening candidate. The database
exports and persisted records keep their existing shapes.

The [opening check](../../tests/financial_opening.py) compares the separate and
combined calls on the same seed, exercises a pack that opens Social Security
first, and rejects an opening that skips a database. Custom record rules expose
consecutive draws to check the order within each person.
