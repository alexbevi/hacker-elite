# World generation and computer storage

[All content contracts](../CONTENT_PACKS.md). Read only the affected domain.

### Criminal-database role and cypher storage

HESESS01 body 21 requires `state.criminal`. Null means preparation is unknown.
An object with exactly `host` means prepared. A null host means known absent;
a string references one canonical computer in company_world. Known absence
needs no generated company world. A present role cannot alias academic, social
or any initialized role, including gateway. C++ checks references and UTF-8/NUL
integrity, without requiring a fixed address, raw name, owner, TYPE or record
contents. It owns no duplicate bank, accounts or fields.

Every body-21 canonical computer also requires `cypher_difficulty`, null for
unknown setup or a nonnegative signed-32 integer. Zero is a known value. This
field is separate from login_difficulty, which continues to describe password
work. A known criminal role does not imply known cypher configuration, completed
challenges or an authentication grant. [Saved challenge facts](#high-security-challenge-and-score-storage)
have a separate owner; [live authority](authentication.md#criminal-and-cypher-child-authority)
and [entry presentation](software.md#criminal-entry-presentation) do not follow from storage.

Bodies 1..20 decode both additions as unknown. They never infer the role from
Global Criminal Database, a retail address, Convictions fields or password
difficulty. New keys under older versions, missing keys in body 21, wrong types,
negative/overflow difficulties and dangling/aliased roles reject. Pure decoding
runs no Lua, consumes no RNG and writes nothing. Normal explicit saves write
body 22 with the unchanged envelope/checksum, preserving banks, stable IDs,
raw fields and other world values. Older engines reject this version. Read-only
probes expose only the role reference; private record and credential payloads
remain excluded.

Role/cypher storage adds no rule or authentication grant. The legacy
player_convictions carrier still round-trips independently; a present role's
[canonical bank owns live history](records.md#canonical-player-criminal-history).
[Selected world preparation](#selected-criminal-world-preparation) supplies
missing candidates. Normal opening activation, purchased cypher work,
editing and criminal offers remain separate gates.
[Native mapping and checks](../evidence/criminal-records.md#ms8e3a-role-and-cypher-storage).

### High-security challenge and score storage

HESESS01 bodies 22 and later require `state.high_security_hacks` and `high_security` on
all canonical computers. Each is independently nullable for uncaptured facts.
A known score is a signed-32 integer, including negative values produced by
native wrapping. Historical totals in older saves remain unknown. Pure decoding
never initializes or increments it; new-player creation starts at zero and
checked final publication counts successful grants.

A known high_security value is an ordered array of objects with exactly `kind`
and `security`. Body 40 supports `password`, `voice` and `cypher`, each appearing
at most once in a list of up to three rows. Bodies 22..39 accept only password
and cypher; a voice tag in an older body rejects. Security is a nonnegative
signed-32 integer; zero is known and values
at or above 10 remain representable. A cypher requirement needs known
cypher_difficulty on that same computer. An empty array is a known empty
requirement set; null is unknown. C++ imposes these mechanism/reference limits
without inserting native requirements or choosing success thresholds.

The computer owns both requirements and completed levels independently of any
criminal role, connection or transient grant. Semantic kind identities replace
native child-page indices; UI navigation remains C++. Digits, locks, task work,
remote pages and live authority are not serialized here. The high-security score
belongs to SessionState independently of any one computer or requirement list.

Bodies 1..21 decode both additions as unknown without inference, Lua, RNG or
writes. Bodies 22 and later require both keys, even when null; older bodies reject them.
Unknown kinds, duplicate requirements, missing/extra fields, invalid types/ranges
and cypher requirements without metadata reject during encoding and decoding.
Normal saves write body 40 with the existing envelope/checksum and slot-generation
contract. Known fields retain their order and values under provider changes.
Selected requirement preparation and partial identities are implemented in the
[child authority contract](authentication.md#criminal-and-cypher-child-authority), and final grants
use [checked publication](software.md#checked-high-security-publication). The
[entry controller](software.md#criminal-entry-presentation) retains the body-22 schema.
[Native persistence and deliberate adaptations](../evidence/criminal-authentication.md#saved-facts-and-transient-state).

### Selected criminal world preparation

`org.hackerelite.base:world.criminal` uses criminal-world-v1, behaviors-v1,
API 1/Lua 5.5 and null state_schema. Its sole export is
`initialize(registered_name: string) -> nil`. It is independent of the existing
world.population exports. Numeric/RNG semantics are unchanged.

[prepareCriminalWorld](../../src/game/company_world.cpp) validates/copies a session
and activates the selected provider only when criminal preparation is unknown.
Missing preparation requires known company and population facts. Known absence
or a known role skips activation and source access. The candidate appends new
companies/hosts/computers; existing people, banks, IDs, roles, files, missions and
fields remain read-only. RNG publishes only with a valid complete candidate.
Provider errors, malformed output, budgets and cancellation fail without fallback
or caller mutation. Full-world opening calls this API after initialized computers
and before challenge authority, initial offers and Contact facts.

Call world once before declarations and return explicit nil. The company-generation
resource, numeric, RNG, land/occupied and new-object creation hosts retain their
bounds and resource precedence. These additional hosts exist during initialize:

```text
company_exists(name: string) -> boolean
person_count() -> integer
person_id(index: integer) -> integer
person_name(id: integer) -> string
person_age(id: integer) -> integer
person_rating(id: integer) -> integer
criminal(address: string) -> nil
cypher(address: string, difficulty: integer) -> nil
account_field(address, account, field, value: string) -> nil
criminal_record(id: integer, sort_field: string) -> integer
criminal_registered_record(sort_field: string) -> integer
record_field(address: string, record: integer, field, value: string) -> nil
legacy_convictions_known() -> boolean
legacy_convictions() -> string
```

Queries observe captured pre-invocation facts. Person indices are zero-based;
IDs are stable saved PersonId values. person_rating returns captured agent rating
or zero for an ordinary person, independently of targetability. Lua owns cohort
filtering/order and sort keys. criminal declares one role referencing a computer
created by this invocation. cypher sets that new computer's optional nonnegative
int32 difficulty once, independently of password difficulty. Omitting it leaves
unknown setup. Neither declaration grants access or completes a challenge.

The record hosts activate selected records.criminal for the captured person or
registered handle with staged RNG. Its Name-bound fields are inserted into the
new role's bank with the supplied sort field, returning the stable new RecordId.
Existing records must contain that field; equal values retain order.
account_field addresses a new Password-bearing account by Name. record_field
patches a field by ID only in a computer created by this invocation. Final
record/session validation applies. No raw containers or pointers are exposed.

legacy_convictions_known distinguishes an unknown compatibility carrier from
known empty/raw bytes. legacy_convictions rejects unknown. Default Lua copies
known legacy bytes into the new registered Convictions field, leaving the carrier
unchanged. C++ rejects a missing-phase candidate with a present role if its
registered history would differ from the known legacy carrier. This migration
integrity check applies to default and custom providers. Known phases skip it,
so later canonical edits remain authoritative while the compatibility carrier
can retain older bytes. Normal opening preserves this authority boundary.

Default Lua chooses Government, retail endpoint/name/security, independent
password/cypher difficulties and the wordlist path. It creates admin/readwrite
complex passwords, then a simple readonly password, ordinary records in captured
person order and the registered record, sorted by Name. Missing Government yields
prepared absence without mask/resource access or RNG. Sources, password algorithms
and cohort/order are replaceable; custom providers may use Lua tables alone.
The supported phase follows existing population/social preparation instead of
interleaving all native record families, so it does not claim full startup RNG
parity. [Native mapping and candidate checks](../evidence/criminal-records.md#ms8e3b-selected-criminal-world-candidates)
cover defaults, replacements, legacy history, rollback and fresh-process retention.
No criminal login, cypher task, editing or offer is enabled here.

### Selected company generation

`org.hackerelite.base:world.companies` uses company-world-v1, behaviors-v1,
API 1/Lua 5.5 and null state_schema. Base 0.127.0/runtime v126 add this nineteenth
provider and its sole export `initialize() -> nil`. Numeric patches are unchanged.
Every default/replacement uses ContentSet::activate; there is no fallback after
an invalid result, script error, budget exhaustion or cancellation.

[prepareCompanyWorld](../../src/game/company_world.cpp) validates and copies the
world, then activates generation only when company_world is unknown. The
application supplies a synchronous CompanyWorldSource for the mounted dataset
and selected 594x315 mask during session opening. Tools without a dataset can
leave this domain unknown. Known facts, including a known-empty world, skip
provider activation and resource access. Missing facts generate once in the
opening candidate; restoring/publishing that candidate writes nothing until an
explicit save. New-world publication uses the existing checked first save.

The hosts below exist only during initialize. Call world once before declarations,
emit an ordered candidate and return explicit nil. C++ validates every resulting
identity, text recipe, file bank and reference before returning it together with
the final RNG. The original state is untouched on success or failure. A declaration
can reference a company/public computer emitted later in the same candidate.

```text
world() -> nil
resource(key: string) -> string
random(minimum, maximum: integer) -> integer
random31() -> integer
land(x, y: integer) -> boolean
occupied(x, y, margin: integer) -> boolean
company(name, mailbox, public_host: string, type, size, growth, alignment: integer,
        mailbox_targetable: boolean) -> nil
computer(address, raw_name, company, name_id, owner_id: string, x, y: integer,
         listed: boolean, display: integer, targetable: boolean,
         type, trace_speed, trace_action, login_difficulty: integer,
         running, externally_open: boolean) -> nil
system(address: string, type, level: integer, enabled: boolean) -> nil
account(address, name, password: string, security: integer) -> nil
bank(address: string, capacity: integer) -> nil
```

resource reads only relative mounted `data/` keys, normalized by the resource
owner. Absolute/traversal/dot/empty components reject before reading. Each of at
most eight distinct keys returns at most 65,536 raw bytes, cached for the one
invocation. It grants no filesystem access or pack-directory override. Retail
precedence remains the Resources contract. Lua chooses every path, parses the
bytes, composes identities and decides token reuse. A provider can instead use
Lua tables without calling resource; the C++ owner has no retail name/password
path or fallback pool. Final raw identities/credentials still require valid UTF-8.

random uses inclusive signed-32 bounds and the staged session RNG, including a
draw for a fixed range. random31 draws 0..INT32_MAX. Both publish RNG only with a
valid complete candidate. The eleven existing extended-math/binary32 hosts are
also available, with invocation-local handles and their existing limits. land
reads the mask's red channel; occupied checks the inclusive square margin around
the candidate's host coordinates. Coordinates are x 0..593/y 0..314, margin
0..594. These observations do not choose placement attempts or consume RNG.

computer adds a distinct new host plus canonical computer facts. name_id and
owner_id are qualified, selected-provider-authorized catalog IDs with exactly
the string argument `company`. Raw names/owners remain independent of these
recipes. The default uses `world.computer.public`, `world.computer.internal` and
`world.company.name` in org.hackerelite.base. display is 0..2. system/account/bank
can change only computers created by this invocation; bank creates one empty
FileBank with capacity 0..65536. All body-10 limits above apply, and the whole
session remains limited to 256 hosts. No file-placement or navigation host exists.

The default Lua provider creates 30 ordinary type-2 companies and each company's
public/type-1 and internal/type-2 hosts. It chooses `data/companya.txt`,
`data/companyb.txt` and `data/wordlist.txt`, consumes the first composed name and
keeps the second, retains the recovered token-pool/normal-number/security rules,
and emits one admin record per internal host. Other computer families, background
files/logs, stock history, other people/agents and native warm-up are not generated.
Internal banks begin empty for later mission placement. Omitted native draws mean
this supported population has its own deterministic sequence, not full native
startup RNG parity. MS2b1 implements canonical authentication/security. Ordinary
type-2 host UI routing and canonical employer-mail dispatch are implemented.
Initial ordinary offer generation remains MS3.
The [evidence](../evidence/ordinary-missions.md#selected-company-population)
records these differences and the independent arithmetic/name-order vectors.
