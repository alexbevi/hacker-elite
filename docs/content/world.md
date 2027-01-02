# World generation and computer storage

[Content pack contracts](../CONTENT_PACKS.md)

Jump to [company generation](#selected-company-generation), [computer activity](#computer-activity),
[fixed services](#fixed-services-during-session-opening) or [LAN definitions](#mounted-lan-definitions).

### Computer Revelation birth observations

The optional `computer-revelation-v1` feature adds one host to the selected
company, population/social, criminal, financial, person, File Server,
Internal Services and initialized-computer birth adapters:

```text
revelation_version(address: string, version: number) -> nil
```

Call it once after declaring that computer in the current candidate. C++ checks
that the address belongs to this invocation, the observation is still unknown,
and the value meets the [saved binary32 contract](sessions.md#saved-revelation-observations).
An existing computer cannot be changed through this host, even when an initializer
is preparing a missing role. Financial-record-only and later metadata phases do
not expose it. A provider without the feature cannot call it. Omission leaves
unknown history; the adapter supplies no fallback value.

Default birth scripts explicitly pass `0.0`, matching the native constructor.
The call consumes no RNG and changes no clock, files, logs or other
computer facts. A replacement can capture another valid observation, or omit it.
The full candidate, including these observations, uses existing validation,
publication and saved restoration. A rejected call or later script failure
publishes nothing. Known world/role phases and reused File Servers keep their
saved observations without invoking birth rules.

The birth observation records the initial state. Infection, recovery and
destruction news have separate rules. [Native contract](../evidence/ordinary-missions.md#remove-computer-generation-and-completion).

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

`hacker-elite:world.criminal` uses criminal-world-v1, behaviors-v1,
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
or caller mutation. The [new-session record opening](records.md#new-session-record-opening)
can call this initializer before people are generated. Older providers and
missing saved domains can use the captured population path.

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
complex passwords, then a simple readonly password. Each word selection retries
vacant slots in the allocated wordlist blocks. Ordinary records in captured person
order and the registered record use Name sorting. Missing Government yields
prepared absence without mask/resource access or RNG. Sources, password algorithms
and cohort/order are replaceable; custom providers may use Lua tables alone.
The supported phase follows existing population/social preparation instead of
interleaving all native record families, so it does not claim full startup RNG
parity. [Native mapping and candidate checks](../evidence/criminal-records.md#ms8e3b-selected-criminal-world-candidates)
cover defaults, replacements, legacy history, rollback and fresh-process retention.
No criminal login, cypher task, editing or offer is enabled here.

### Selected company generation

`hacker-elite:world.companies` uses company-world-v1, behaviors-v1,
API 1/Lua 5.5 and a null state schema. Its sole export is `initialize() -> nil`.
Every default/replacement uses ContentSet::activate; there is no fallback after
an invalid result, script error, budget exhaustion or cancellation.

[prepareCompanyWorld](../../src/game/company_world.cpp) validates and copies the
world, then activates generation only when company_world is unknown. The
application supplies a synchronous CompanyWorldSource for the mounted dataset
and selected 594x315 mask during session opening. Tools without a dataset can
leave this domain unknown. Known facts, including a known-empty world, skip
provider activation and resource access. Missing facts generate once in the
opening candidate. [Fixed-service opening](#fixed-services-during-session-opening)
can run the same initializer against a private prefix of fixed companies and
computers. Restored preparation writes nothing until an explicit save.

When a mounted mask is needed, the
[placement selector](../../packs/hacker-elite/src/game/world/placement_mask.lua)
`hacker-elite:world.placement-mask` exports `select(defcon: boolean) -> string`.
It requires `world-placement-mask-v1`, has no state schema or host operations,
and returns a mounted resource key of up to 127 bytes. The bundled selector
chooses the Defcon or standard mask using the profile's dataset flag. The
[loader](../../src/game/session_creation.cpp) reads that key through normal
archive precedence, decodes the TIFF, and scales it to 594×315. Opening,
restore, and later generation use the same selector. An invalid choice or
missing resource aborts the candidate without trying the bundled mask.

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
The default world providers scale coordinate draws to bounds 593 and 314,
retry water samples and accept the 33rd land sample even if its neighborhood
remains occupied. [Native placement](../evidence/session-start-date.md#scaled-world-placement)
records the draw and validation order.
For new generated locations, four scaled bound-1000 draws supply the dotted
address fields in reverse order. The population provider draws ten scaled
digits for each voice-phone number.
[Native address generation](../evidence/session-start-date.md#generated-world-addresses)
records the formatting and standalone collision handling.

computer adds a distinct new host plus canonical computer facts. name_id and
owner_id are qualified, selected-provider-authorized catalog IDs with exactly
the string argument `company`. Raw names/owners remain independent of these
recipes. The default uses `world.computer.public`, `world.computer.internal` and
`world.company.name` in hacker-elite. display is 0..2. system/account/bank
can change only computers created by this invocation; bank creates one empty
FileBank with capacity 0..65536. Company/computer integrity limits apply, including
the [512-host storage contract](sessions.md#saved-world-capacity).

`company-mainframe-creation-v1` exposes `create_mainframe(company: string) -> string`
for the selected [mainframe factory](#selected-central-mainframe-creation).
`company-lan-creation-v1` exposes `create_lan(company: string) -> string` for
the selected [LAN factory](#selected-lan-creation). Each host accepts one
request per company declared by the current initializer. A factory sees the
current RNG, hosts, map and resource cache. It returns its address to Lua,
or an empty string for a LAN decline. Its RNG advances the enclosing
initializer before the next draw. The computer and all its contents stay
private until the enclosing world validates. A failure rejects the whole
opening. Providers opt in to each host separately.

`company-access-terminal-v1` exposes `access_terminal(address: string) -> nil`.
Call it after declaring a new untargetable type-0 computer to capture its
`access-terminal` layout and empty log bank. The company initializer chooses
the terminal count, locations and fields.
The pack version stays at 0.1.0. Terminals use [save body 78](sessions.md#saves-and-compatibility).
Financial initialization can opt in to the same company creation hosts.
[Financial preparation](financial-world.md#selected-financial-world-preparation)
describes the scope and default bank-company order.

The default Lua provider creates 30 ordinary type-2 companies, each with a
public/type-1 host, an internal/type-2 host, a private unlisted type-4 mainframe
and an unlisted TYPE 0x40 LAN, in that order. It then adds `size // 20` listed
access terminals before drawing the next company. Terminals with the same
company name retain separate addresses and logs. The default chooses `data/companya.txt`,
`data/companyb.txt` and `data/wordlist.txt`, consumes the first composed name and
keeps the second, retains the recovered token-pool/normal-number/security rules,
and emits one admin record per internal host. During full warm-up
preparation, the default also calls `create_internal_services(company)` after
public access and before the mainframe. The selected factory seeds files and
logs before the administrator password. Ordinary wordlist draws for Internal
Services, the mainframe, the LAN and the selected public-bank factory sample
the allocated extent in 100-slot blocks and retry vacant slots. Independent
or date-only company preparation starts with empty Internal Services file banks.
[Plot-company births](#plot-company-startup) use the same mainframe and LAN
factories after mounted LAN startup.
The [evidence](../evidence/ordinary-missions.md#selected-company-population)
records these differences and the independent arithmetic/name-order vectors.

### Company stock initialization

`hacker-elite:world.company-stock` requires `company-stock-v1`
and has no provider state. The ordinary and financial world constructors and
the fixed-service opening can call `initialize_stock(company)` once for a
company born in their current invocation. The ordinary constructor calls it
after the LAN and any access terminals. The bank company calls it after its
LAN and before the public bank location and account cursor draws. The opening
population initializes Government's stock after its LAN. Both opening paths
use the same binding, which accepts one stock initialization per newborn company.

The first stock request in a constructor uses the stateless
[`world.company-stock-initializer`](../../packs/hacker-elite/src/game/world/company_stock_initializer.lua)
selector. It exports `select() -> nil`. With `company-stock-initializer-v2`,
call `host.bind(rule, days)` once with a nonnegative signed 32-bit calculation
period. Use a bare Hacker Elite rule ID or a qualified ID in Hacker Elite or
the selector provider's pack. All births in the invocation use that rule and
period. The bundled selector chooses `world.company-stock` with zero days.
The earlier `company-stock-initializer-v1` exports the same entry and calls
`host.bind(rule)` for a zero-day period.

The C++ host passes the selected period to `grow(month, days, size, growth) -> integer`.
The zero-based month comes from the candidate's date.
`host.price(index)` reads a staged signed quote. `host.quote(index, value)`
can write each of the twelve slots once. With `company-stock-active-month-v1`,
the rule calls `host.active_month(index)` once to choose which written quote
becomes active. The bundled rule chooses the calendar month. Earlier rules
still publish the calendar month's quote and must write that slot. The
result is the new signed 32-bit size. Hosts also supply the session's
`random31` and the existing extended arithmetic and binary32 stores.

The default leaves size unchanged at zero days. It draws the current month's
quote with 30-percent variance and a minimum of one. The quote follows the
Linux x86 extended arithmetic, including cases where the x86-64 result
truncates to a different price. It then walks backward through the zero slots,
wrapping at January and stopping at the first nonzero quote. The old quote
draw at size zero returns -1 and consumes a draw. New company history starts
with twelve zeros and month index zero, including constructors that leave
the initial quotes empty. The selected result and RNG advance together with
the private world candidate.
[Opening quote comparison](../evidence/session-start-date.md#linux-x86-64-constructor-order-and-normal-draws).

Body 83 optionally saves the month index and twelve signed prices in the
company's `stock` object. Records without that object keep stock history
unknown. Opening retains saved quotes and their RNG position. The current
default opening uses 24 February for the birth month before dispatching the
opening calendar. Tools and date-only replacements use their chosen start date.
The plot-company constructors still need their birth sequence.
[Native mapping](../evidence/ordinary-missions.md#company-stock-initialization).

### Monthly company growth

The [stateless pack event](sessions.md#stateless-pack-events) `company-growth`
uses its [Lua handler](../../packs/hacker-elite/src/game/world/company_growth_event.lua)
to apply growth and requeue from the saved deadline. The owning event
registers the company-stock effect. The default handler selects its growth
and stock rules through the
[shared company stock operations](sessions.md#event-company-stock-effects).
The selected rules update the private world candidate in Lua traversal order.
The handler uses [shared cadence](sessions.md#recurring-cadence) for its successor.

The [Lua compatibility selector](../../packs/hacker-elite/src/game/world/company_growth_compatibility.lua)
binds legacy operations for the original event or a handler declaring
`company-growth-v1`. Only the original event receives the short aliases.
Handlers declaring `pack-company-stock-effects-v3` use the registered effect
exclusively.

Older handlers declaring `company-growth-effects-v1` can still prepare and
consume individual updates with `host.prepare_company_growth()` and
`host.apply_company_growth()`, then publish RNG with
`host.publish_company_growth_rng()`. Other earlier handlers can use
`host.grow_companies()` and `host.company_growth_deadline(date)` or the
original event's `host.apply()` and `host.next_deadline()`. These operations use
[`world.company-growth-legacy-rules`](../../packs/hacker-elite/src/game/world/company_growth_legacy_rules.lua),
a stateless `company-growth-legacy-rules-v1` selector with `select() -> nil`.
It calls `host.bind(growth, stock)` with bare Hacker Elite IDs or qualified IDs
in Hacker Elite or the selector provider's pack. One selected pair applies
throughout the dispatch. The bundled selector binds `world.company-growth` and
`world.company-stock`. The growth behavior requires `company-growth-v1` and
declares no provider state. `next_deadline(date, initial) -> integer`
receives the opening date for a missing event and the recorded deadline on
recurrence. The default uses the opening date for new worlds. A restored
world with known history and no event starts on day one of the next month
at the same time of day, the same cadence used for recurrence.

When the queue lacks a growth event, `seed_allowed(company_count, history_count) -> boolean`
provides the recommendation used by the selected
[opening schedule](mission-scheduling.md#opening-registration). The schedule
chooses the eligibility rule, cadence and stateless event. Seeding requires a nonempty set of
companies and a known stock history for every one. A replacement
can decline registration. C++ checks for complete histories in registration and
saved events. Growth providers without this optional export retain the original
eligibility rule.

The handler calls `apply(company_count) -> nil` once for each due event.
Providers declaring `company-growth-indices-v1` receive one-based indices
in saved company order. Use `host.company_compare(first, second) -> integer`
to compare the captured names in native byte order. The sign gives their
ordering. The [bundled traversal](../../packs/hacker-elite/src/game/world/name_tree.lua)
reconstructs the insertion tree in Lua and visits its root, left subtree
and right subtree. Providers can choose any order or subset of the captured
indices.

Providers declaring the earlier `company-growth-order-v1` call
`host.company_order(traversal)` once to use `name-preorder` or `storage`.
Earlier providers without either feature use the name traversal automatically.
Both paths resolve `hacker-elite:world.company-growth-traversal` for name
order. This stateless `company-growth-traversal-v1` rule exports
`run(company_count) -> nil`, reads `host.company_compare(first, second)` in
saved company order, and calls `host.visit(index)` for each company in the
chosen order. The bundled rule uses the same Lua name tree as the indexed
provider. The host requires a complete permutation before accepting growth.
Lua reads the signed
rate with `host.growth_rate(index)`, requests `host.grow_stock(index, days)`
and publishes the new signed rate with `host.set_growth_rate(index, rate)`.
Each stock update requires exactly one matching rate update. Extended
arithmetic handles expire after setting a rate so each company has fresh
scratch space. The stock rule uses the actual dispatch month and staged RNG.
The default grows every company for 30 days and varies the prior rate by
20 percent. Older providers can still use
`advance(growth) -> integer` and `host.grow_company(days)` once per company.
For these providers each Lua traversal visit stages that company's stock
and rate update. An invalid or incomplete traversal discards all staged
updates and RNG.

The live scheduler identifies growth by pack and event name. The save reader
converts historical typed rows to `hacker-elite:company-growth` with an empty payload.
The first pending event uses the reserved growth slot. Additional growth events
use ordinary queue capacity.
Tied events each update the candidate history in order and schedule their
own successor from the saved deadline. Size, growth rate, history and the
successor are staged with the RNG and other due work. A failed or stale
batch leaves the accepted world intact. The caught fine rule uses the
resulting size and signed division toward zero. [Native mapping](../evidence/session-start-date.md#monthly-company-growth).
The [Lua rule tests](../../tests/lua/game/world/company_growth_test.lua) check
cadence, signed growth and draw order. The
[Lua growth replay](../../tests/lua/scenarios/company_growth_replay.lua) compares two
due periods and a fresh-process restart under default and replacement rules.
The contract also exercises a replacement that updates a subset in saved order
and opens the saved size-based fine in the Mission pane.

### Computer activity

The opening calendar and live world updates run a computer sweep after the
shared world-update gate admits a tick and before recipient mail and due
callbacks. Live activity requires captured canonical computers and the local
Gateway role. Older saves can participate as soon as opening has those facts.
With the default v11 security rule, a connected update stages the computer
sweep before the Player's monitor, pursuit and physical trace. When the sweep
disconnects the Player, the tick continues with recipient mail and scheduled
callbacks. The v10 security contract keeps its combined update before the sweep.
The selected `hacker-elite:world.computer-activity`
requires a computer activity feature, API 1 and `behaviors-v1`. It exports stateless
`update(computers: integer, locations: integer) -> nil`. Computer names and
location addresses reconstruct their respective tree orders. Both sets use
one-based indices. Locations include saved hosts without computers.

`computer-activity-order-v1` gives the activity rule control over computer
visits. Call `host.visit_computer(position, traversal)` once per computer.
`name-preorder` maps a position in the native name-tree preorder to a
computer index. `storage` uses its position in the captured computer list.
The returned index identifies the current visit and is the only computer
index accepted by read and write operations until the next visit. The pack
can choose positions in any order. Duplicate, missing, out-of-range or
wrong-computer operations reject the sweep, including its staged effects
and RNG. Providers without this feature receive preorder indices directly.

The bundled rule uses `computer-activity-key-order-v1` and the shared
[Lua tree module](../../packs/hacker-elite/src/game/world/name_tree.lua).
`host.computer_name_order()` sorts the captured names by raw bytes.
`host.location_address_order()` sorts the current host addresses, including
locations added earlier in the sweep. Each returns a sequence of one-based
storage indices as unsigned 16-bit little-endian values. Equal keys use
reverse storage order. Lua builds the native preorder and passes storage
indices to the checked operations. Compatibility traversal uses the same
[world name order](#world-name-order) as the factories.

The bundled rule scales 31-bit portable draws for the file and log gates,
file suffix and size, and source location. A file gate runs only when the
computer has a live file. The log gate still runs if the file attempt fails.
[Native activity draws](../evidence/session-start-date.md#scaled-computer-activity-draws).

| Host operation | Result |
| --- | --- |
| `running(computer: integer) -> boolean` | Read the captured running flag. |
| `has_files(computer: integer) -> boolean` | Report whether a known file bank has a live entry. |
| `random(minimum, maximum: integer) -> integer` | Draw inclusively from the world candidate's RNG. |
| `add_file(computer: integer, title: string, size: integer) -> boolean` | Legacy file operation. Request a type-1 file with no encryption or compression, version 1.0 and software type 0. |
| `add_log(computer, source: integer, caption: string) -> boolean` | Legacy log operation. Append a paired current-date file-access entry with a single-space owner, kind 1 and suspicion 0. Return false for an absent or full log bank. |

With `computer-activity-file-fields-v1`, use
`add_file(computer, title, size, kind, encryption, compression, version, software_type) -> boolean`.
A running computer accepts one file request per sweep. A file request and
shutdown cannot share a visit. The activity rule supplies the title, positive size,
nonnegative signed-32 metadata and a numeric version from 0 to 1000. The
host validates the record and uses first-free placement and the bank's next
file ID. Return false if the bank is absent or lacks space, an entry slot or
an identity. Failed placement leaves the bank and next ID intact and
preserves draws already taken. An invalid record discards the sweep,
including staged effects and draws. The bundled provider selects the same
metadata as the legacy operation.

With `computer-activity-log-fields-v1`, use
`add_log(computer, source: integer, caption, owner: string, kind, suspicion: integer) -> boolean`.
A running computer accepts one log request per sweep. Lua supplies the raw
owner, signed-32 kind and suspicion, and a qualified catalog key for data[0].
The host resolves text from the catalog owner's default locale. It captures
the date, checks the selected source and log fields, and appends identical
visible and original entries. The other data fields stay null. An absent or
full bank returns false. Invalid fields or an unauthorized catalog key
reject the sweep and discard earlier staged writes and draws. The bundled provider supplies the same fields as the legacy
operation.

With `computer-activity-log-order-v1`, append a traversal string to either
`add_log` signature. `address-preorder` uses the address tree and `storage` uses
the host list in insertion order. Both include locations without computers.
Call `location_count()` for the size of that list when drawing a source
position. The host resolves the one-based position against the candidate's
current locations, including hosts added earlier in the sweep. The bundled
rule builds the address preorder on the first log draw and rebuilds it if the
list grows. `address-preorder` is the implicit order for older providers. An
invalid traversal or source rejects the sweep.

`computer-activity-v2` adds three hosts. `infection_version(computer)`
returns the captured version or zero if it is unknown. `infection_age(computer)`
returns elapsed game seconds for a positive infection with a known date and
plot list, or -1 otherwise. `shutdown_infected(computer)` requires a positive
version, a known date and both banks on a running computer. It puts the computer
offline, empties both banks and removes the address from the plot list if
present. Formatting the file bank marks deletion pending. The computer retains
the pending deletion flag and active version until
[offline recovery](security.md#selected-offline-recovery). The saved infection
date also survives recovery. Runtime v394 records the pending deletion on timed
shutdown.

`computer-activity-v4` replaces the bundled shutdown with
`shutdown_infected_effects(computer, effects)`. Bit `1` is required and takes
the computer offline. Lua can add `2` to format files, `4` to clear logs,
`8` to remove the address from the active infection list, `16` to run the
selected transmission, and `32` to invoke the selected shutdown recovery
callback. The removal scan advances after deleting a row. It can leave an
adjacent duplicate for a closed campaign notice. Transmission accepts any
captured positive infection version and runs before the local updates.
Recovery observes the chosen updates.
Going offline disconnects the Player when the dialed address matches the
computer's primary address. A modem route to the same computer stays connected
through timed shutdown as of runtime v447. The ordinary log draw follows any
disconnect. The callback, disconnect, banks and RNG publish together.
A later failure drops the whole candidate.

Runtime v413 adds the explicit effects API. Earlier providers keep their
shutdown bindings.

With `computer-shutdown-order-v1`, use
`shutdown_infected_in_order(computer, sequence)`. The sequence is a list of
space-separated steps drawn from `spread`, `stop`, `format-files`,
`clear-logs`, `untrack`, and `recover`. Use each step at most once, include
`stop`, and place `recover` after it if requested. The selected callbacks
observe the state produced by earlier steps. The host checks the sequence
before staging effects and handles the primary-address disconnect after the
last step.

Runtime v1071 adds the ordered shutdown API. Runtime v1072 adds
`computer-shutdown-order-v2`. This version exposes `computer_address(computer)`
and `dialed_address()`. The latter returns the current route endpoint as dialed,
including a modem address, or an empty string when disconnected. The sequence
can include `disconnect` once after `stop`. The step requires an active connection
and invokes its checked teardown, including the disconnection log. The rule
chooses when to request it. Earlier bindings retain their automatic disconnect.

The bundled rule runs for versions above 1.0 strictly after 180 seconds. It uses
the order above and adds `disconnect` at the end if the dialed address equals the
source computer's primary address. The ordinary log draw follows the sequence.

`computer-activity-v3` invokes `hacker-elite:world.plot-transmission`
before locally shutting down an infection above 1.0. Versions
`plot-transmission-v1` through `plot-transmission-v3` export
`spread(trace: integer) -> nil`. Trace is
0 for idle, 1 for an active trace, and 2 for a trace that reached the Player.
Runtime v1075 adds `plot-transmission-v4` with
`spread_facts(tracing: boolean, cursor: integer, last_hop: integer) -> nil`.
Version 4 providers may also expose the legacy `spread` signature.
The cursor and final hop are zero-based positions in the captured route.
Without an active connection the host passes false, zero and zero.
The bundled Lua rule treats the trace as complete when it is active and the
cursor equals the final hop. Earlier providers retain the numeric phase.

The `computer_count` and `computer_index` hosts expose the current computer
name index. By slot, the rule can query `computer_name`, `computer_company`,
`computer_type`, `available` (running and targetable), `clean` (captured zero),
`system_count` and `running_systems`. The running count uses enabled systems
whose bypass flag is clear. Runtime v445 supplies the live systems for the
connected computer and the saved systems for other targets. The analogous
company count, index, name and type queries support
`internal_services(company)`, which stages a
new computer through the selected factory and returns its slot. The base
rule multiplies a 31-bit session fraction by the eligible computer count
and truncates it to select a slot. For a birth, each attempt uses the same
calculation over the full company index and retries ineligible companies.
The second target lookup sees the first birth's name index entry. An older
ineligible computer with that name can force a second birth. The source computer's final ambient log can
use a newborn address in the same sweep. The newborn runs its own
ambient update on the next sweep.
[Log source after fallback](../evidence/ordinary-missions.md#new-location-in-a-shutdown-log)
[Transmission fallback evidence](../evidence/ordinary-missions.md#transmission-fallback-during-a-computer-sweep)

Version 2 adds `attempt(computer, succeeded)`
for a running computer with captured zero. Every call increments a known
attempt total by one with unsigned 32-bit wrap. Success also records the
source version and current world date. The existing `infect(computer)` host
records a successful attempt with the same requirements. Older saves keep an
unknown total.

Versions 3 and 4 also export `choose(mask: integer) -> integer` for
[direct scene launches](sessions.md#campaign-scene-infection-launches).
It returns a one-based computer slot in the current candidate. The chooser
has the world queries, RNG and factory host. The clean-version and security
queries and infection hosts are available during `spread`. Version 1 and 2
providers still support spread. A scene that asks one of those providers to
choose a target rejects the update.

The default draws once from mask 2 and once from mask 6 before attempting
either target. Later timed shutdowns in the same sweep select from the current
candidate, including earlier stops. Scenes use the same selector for
individual draws.
[Paired shutdown evidence](../evidence/ordinary-missions.md#two-timed-shutdowns-in-one-computer-sweep)
The selector follows the computer-name index, keeps duplicate name
weighting and excludes Government, offline and untargetable computers.
An empty pool uses the ordered company draw and Internal Services factory.
A completed trace resists either transfer. An active trace resists a computer
whose security systems are all running. A repeated draw can count twice
when resistance keeps the target clean. Draws of an already infected computer
or one whose version is unknown leave its history alone. New infections and
births publish with the source shutdown and later effects. Activity version 3
also exposes `location_count()` so the ordinary log draw includes locations
created earlier in the sweep.

The selected `hacker-elite:world.plot-outbreak` provider declares
`plot-outbreak-v1` or `plot-outbreak-v2` and exports a stateless
`observe(date: integer, address: string, active: integer, attempts: integer) -> nil`.
It runs after a successful transmission, console launch or scene that starts
a new infection. `active` includes the new address, and `attempts` is `-1` when
the total is unknown. The rule has `random`, `news` and `schedule_scene` with
the same arguments and queue limits as scene rules. Its effects and RNG draws
publish with the parent update. Version 2 requires `campaign-state-v1` and
adds the provider-owned state hosts in runtime v434. The base rule uses them
to set its release flag and queue [GrandTour victory](sessions.md#grandtour-victory).

The default draws a one-in-1,000 file chance for each running computer with
a live file. A hit draws a suffix and size, then tries to place a file named
`com-data-<suffix>`. The independent one-in-1,000 log chance runs
for every running computer. A hit draws one location and uses the file-access
caption. A refused insertion retains the draws. Invalid or repeated requests,
script errors and cancellation discard staged banks and RNG together. Saved
games retain the resulting files and logs through their existing storage.
Live ticks that only draw RNG check computer identities, running flags, file
presence and location count before publishing the new seed and cursor. Ticks
that request a bank change use the full world proposal, including the Files
and Logs page preflight. A rejected proposal retains the accepted world.
The [startup check](../../tests/session_startup.py) covers the default draws,
replacement activity, rollback, saved live changes and publication after a save
retry. It also checks timed shutdown, counted attempts, transmission and
outbreak rollback, an empty-pool birth, campaign callback order and connection
retirement.
[Native mapping](../evidence/session-start-date.md#opening-notifications-and-object-updates)

### Fixed services during session opening

In a new session with unknown world domains, the selected `world.population`,
`world.companies` and `world.initialized-computers` can declare
`fixed-world-opening-v1`. The population and criminal providers also declare
[`record-opening-v1`](records.md#new-session-record-opening). This lets the
population initializer prepare the supported Government services and record
databases before asking for ordinary companies.

Before `open_record_worlds()`, this population invocation can use
`create_internal_services(company: string) -> string` with
`internal-services-v1`. The existing `create_mainframe`, `create_lan` and
`initialize_stock` hosts are also available here under their respective
features. They take only companies declared in that invocation and accept one
call per company. The selected rules see the same candidate and carry forward
their RNG before the next construction or database step. Runtime v315
exposes these hosts to the opening population.

An initialized-computer provider with `fixed-gateway-opening-v1` runs its
existing `initialize(true)` export in two fresh activations. The scoped
`opening_phase() -> string` host returns `gateway` during local gateway
creation and `services` after record database creation. The first
activation declares exactly the local computer, its owning company and its
Gateway role. The second receives those captured facts and adds the remaining
roles without declaring the gateway again. The staged RNG continues between
phases. The default captures the InterNIC and Player-bank
[password challenges at birth](records.md#selected-initialized-computer-candidates).
Runtime v314 adds the phase host and v316 adds the services-phase challenge
writer. Both use existing saved fields.

When the population provider declares `opening-gateway-phase-v1` and the
initialized-computer provider supports `fixed-gateway-opening-v1`, the phased
opening gives population `open_gateway() -> nil`. Call it once before
`world()`. It runs the gateway activation on the opening candidate and returns
its RNG state to population. The gateway company is already present when
Government is declared. Older population providers get the same gateway
activation before their initializer runs. The new host is absent when the
selected initialized-computer provider has no gateway phase.

With `fixed-site-opening-v1`, the services phase also receives
`fixed_land(x, y) -> boolean`, `fixed_occupied(x, y) -> boolean` and
`fixed_location(x, y, address, text_key, name, owner, listed) -> nil`.
Coordinates use the checked world mask. Occupancy tests the one-pixel margin
against locations already on the candidate. Fixed services use the same
scaled draws and retry limits as generated company and device locations.
A fixed location owns its display recipes and must receive a matching
computer in the same invocation.
`initialize_stock(company) -> nil` initializes a company declared in this
phase once at the current game date. The password writer also accepts newly
declared fixed sites.

When both `session.initialize` and `world.initialized-computers` declare
`ordered-fixed-locations-v1` and the selected providers support phased opening
and deferred registration, bootstrap provides `defer_fixed_locations() -> boolean`.
It returns true and the initializer leaves only the local host. During services,
`service_location(x, y, address, name_key, owner_key) -> nil` adds a listed,
untargetable location with the existing `session.initialize` catalog recipes.
`player_bank(address) -> nil` binds the pending account to a new type-8
Player-bank role before its cursor is seeded. `service_link(address) -> nil`
appends a new non-bank service role to the Player's remembered links. The selected
file initializer runs after services populate their hosts. The default provider
adds InterNIC followed by Uplink's public access server. The bank, Internal
Services and Test Machine links arrive during [registration and delivery](sessions.md#opening-player-registration).
Runtime v322 added the service bindings.

The population provider can declare `opening-fixed-services-v1` to receive
`open_fixed_services() -> nil`. Call it once after the record database phase.
It runs the selected initialized-computer provider. During warm-up, the default
population script then requests the [public connection](sessions.md#session-starting-date-and-world-warm-up).
Call `open_companies() -> nil` once before banks and people. It appends ordinary
companies using the selected `world.companies` initializer, with the fixed locations visible to placement
checks. Its write hosts modify only new companies and computers. The same
candidate RNG continues across the two steps and back into the population rule.
Older phased providers use the combined `open_companies()` operation.
Full warm-up can also carry the
remaining name tokens from the company phase into bank creation.
[Opening company name pools](financial-world.md#opening-company-name-pools)
The first save publishes the complete world. With `fixed-world-opening-v1` alone the initialized provider runs once
after the record databases without the phase host. Older world providers use
the company-first path. Saved worlds keep their captured order and roles.

The default creates the Player company and local gateway first. It declares
Government's public server and mailbox, builds Internal Services, its mainframe
and its level-zero LAN, then initializes its stock history. The database births
follow, then InterNIC, the stock market, Protovision, OCP, Steve Jackson Games
and Introversion. Uplink's public, internal, test and credits sites follow
before its bank. OCP, Steve Jackson Games and Introversion have stocks and
untargetable mailboxes at their own sites. Full warm-up preparation reserves
Protovision's fixed location, builds its owning company and ordinary services,
then installs the untargetable type-0 site computer. The company's mailbox uses
its public server, and actor preparation places it after Government and before
OCP. Date-only preparation keeps the single fixed site and raw affiliation.
Each fixed location is drawn at its own constructor. Fixed-service passwords
use [scaled draws](../evidence/password-administration.md#scaled-credential-draws)
over the allocated wordlist blocks and retry unused slots. For the bank,
the position precedes the four reversed address draws, cursor and
administrative password. Legacy preparation retains its captured locations
and bootstrap links. The market birth declares the
`stock-market` role. On restore, selected `world.stock-market.recover()` can
recognize an existing site through the read-only `existing_site(address, name,
company)` host. An empty result leaves the role absent. Recovery tags the
existing unassigned type-0 computer in the private session candidate and
consumes no RNG. It creates no locations, accounts or prices. The
[save contract](sessions.md#saves-and-compatibility) records the role.
[Stock market quote pages](authentication.md#stock-market-quotes) read
the captured prices. The [administration menu](authentication.md#stock-market-administration)
reads the market computer's access logs. [Registration](authentication.md#stock-market-registration)
adds accounts to the market computer's record bank and remembers their
codes. [Holdings and trade](authentication.md#stock-market-holdings-and-trades)
use the saved company shares and current quote.

With `company-factory-v1`, the selected initialized-computer rule can call
`create_site_company(name: string, type, size, growth, alignment: integer)`
during the full warm-up services phase. With `site-company-selection-v1`,
[`world.site-company-selector`](../../packs/hacker-elite/src/game/world/site_company_selector.lua)
exports a stateless `select(name: string) -> nil` and calls `host.bind(factory)`
once. The target can be a bare Hacker Elite ID or a qualified ID owned by
Hacker Elite or the selector provider. The bundled selector binds
`world.company-factory`, which packs can replace directly. The selected
factory's stateless `create` export takes the same arguments as
`create_site_company` and returns nil. Saved service labels use the stable
`hacker-elite:world.company-factory` catalog authority. The factory admits one
company with the requested name and a new public service. Its declared
computers belong to that company. The default shares the ordinary company
constructor for public access, Internal Services, mainframe, LAN, access
terminals and stock. It publishes through the opening candidate and resumes
the fixed-site rule with its updated RNG.
The ordinary officer phase fills the company's director and administrator.
[Native constructor and draw order](../evidence/initialized-computers.md#remaining-fixed-site-births)

The opening assigns `ocp-notice`, `sjgames-notice` and `uplink-credits` when
it creates their computers. On restore, the
[notice recovery flow](../../packs/hacker-elite/src/game/world/fixed_notice_recovery.lua)
requires `fixed-notice-recovery-v1` and exports stateless `run() -> nil`.
It queries `host.role_missing(role)` and chooses which missing roles to
try and in what order with `host.recover_notice(role)`. The host rejects
unknown, captured or repeated recovery requests. The default tries OCP,
Steve Jackson Games and Uplink credits in that order.
Each attempt calls the selected stateless
`world.fixed-notices.recover(role: string) -> string`.
The default checks the address, raw computer name and company through the
read-only `existing_site` host. A nonempty result must name a distinct existing
type-0 computer without a role, layout, record database or financial bank.
An empty result leaves the role absent. The recovered roles publish together
on the private candidate without creating locations, drawing RNG or writing
storage. The [Desktop notice pages](authentication.md#fixed-site-notices) route
by role.

The Introversion birth assigns the `introversion` role after its raw password
draw. The selected stateless `world.introversion.recover() -> string` can
identify a saved site with the same read-only `existing_site` host. Recovery
requires an unassigned type-0 computer with a saved password challenge. A
layout, high-security parent, record database or financial bank disqualifies
the site. An empty result leaves the role absent. Recovery leaves the saved
challenge and listing alone. The [notebook](authentication.md#introversion-notebook)
opens through the saved link and shared password controller.

The Protovision birth stores its fixed challenge and `protovision` role
without changing the constructor's RNG order. On restore, the selected
stateless `world.protovision.recover() -> nil` can call
`recognize_site(address, name, company, password, difficulty)` once. The
query recognizes an existing unassigned type-0 computer with the exact raw
identity and no other layout, high-security parent, database or bank. A match
supplies the role and fills a missing challenge. A challenge already saved on
that computer takes precedence. Recovery publishes on the private candidate
and does not write storage. The [game-server entry](authentication.md#protovision-game-server)
uses the captured challenge directly.

[Native mapping](../evidence/initialized-computers.md#remaining-fixed-site-births)
[Opening check](../../tests/financial_opening.py)

### Selected empty file servers

`hacker-elite:world.file-server` requires file-server-v1, behaviors-v1,
API 1/Lua 5.5 and null state_schema. Its sole export is
`create(company: string) -> string`. It shares company_world.lua's location
function with company initialization, through a separate selected behavior and
fresh VM. All default/replacement calls use ContentSet::activate.

[prepareFileServer](../../src/game/company_world.h) requires a valid captured
world and an existing exact company name. It returns an owned ComputerCreation
with a complete world candidate and the selected computer address. It does not
publish a host, grant credentials, create an account or mission, change time or
navigate a screen. The parent composes those outcomes and rechecks its live
inputs before publication. ALL-theft offers and selected campaign delivery
scenes share this factory.
[Campaign scene rules](sessions.md#opening-campaign-state)

Its invocation-only hosts are computer_named(name: string) -> string, random,
random31, land, occupied, computer and bank. The last six use the declarations
and numeric/map contracts above. The extended-math/binary32 helpers retain their
invocation-local handles. No world/company/person/system/account/resource,
financial, mailbox or navigation host exists. Module-time reads/declarations
reject. computer_named searches only captured raw computer names, exactly and
without locale lookup, trimming or case folding; it returns an empty string
when no match exists. Lookup names must be nonempty, NUL-free and at most 127
bytes. Lookup does not read the map or consume RNG.

A command can return a captured computer without changing it, or declare one
new computer and an empty FileBank and return that exact address. A new computer
must belong to the requested company. bank may operate only on that new computer
and may run once. Existing accounts, files, flags, logs and unknown fields cannot
be reset. Extra births, an unavailable/different return address, missing bank,
invalid fields/text, exhausted bounds, provider errors or cancellation return no
candidate. There is no default fallback. The map callback is borrowed only during
this synchronous call, loaded lazily once, validated at 594x315 and read through
its red channel. Reuse therefore works without a map source. Failures redact
private provider/source payloads and preserve typed script failures.

The default composes the raw identity `company + " File Server"` and first reuses
the first exact name match, regardless of its existing kind or contents. It uses
saved computer order for [same-name File Servers](sessions.md#saved-computer-layout).
Otherwise it
uses the native 33-attempt occupied-position rule, land retries and four reversed
0..999 address draws. It declares an unlisted, untargetable type-0 computer with
display 1, trace speed 0, action 1, login difficulty 1, running/open true,
empty records/systems/paired logs and capacity 100. It consumes no password draw.
The later mission generator owns temporary accounts and any required enlargement.
Raw names retain the native 63-byte limit independently of the English
world.computer.file-server/world.company.name display recipes. Overlong names
and address collisions fail explicitly rather than truncating or rerolling.

Replacements may choose lookup/name/location, supported field values, capacity
and RNG policy within that scope. They cannot mutate another computer or add
another world domain. The existing generic computer/file-bank/log storage already
retains the candidate. C++ now captures ComputerLayout::FileServer on each new
birth; [body 52](sessions.md#saved-computer-layout) preserves that fact. It is not
a Lua screen declaration. Reuse preserves the existing layout, including unknown
history. No Lua state is added. Inspection
and codec round trips do not run the factory. Preparation emits no committed
tracing success. [Native recovery](../evidence/file-servers.md) and
[default/custom, reuse, rollback and saved-candidate checks](../../tests/file_server_factory.py)
cover this API. [Dedicated routing](authentication.md#dedicated-file-server-interface)
uses captured layout. [Default ALL selection/publication](mission-generation.md#live-all-theft-generation)
now composes the factory through its selected parent. Empty-pool target creation
and complete paid UI journeys remain separate work.

### Selected Internal Services creation

`hacker-elite:world.internal-services` requires internal-services-v1 and
behaviors-v1, API 1/Lua 5.5 and null state_schema. Its sole export is
`create(company: string) -> string`. The default shares company_world.lua's
location and extended-number helpers through a fresh selected activation.

[prepareInternalServices](../../src/game/company_world.h) accepts an existing
exact company and a borrowed CompanyWorldSource. It returns ComputerCreation
with one new ordinary type-2 computer and its address. It never reuses a captured
computer or edits an existing host, computer, account or bank. The new computer
must belong to the requested company and own a FileBank; its log bank starts
known empty. All other domains and time stay unchanged. Its parent owns live
authority and checked publication. A company can have several type-2 computers
with the same name. Each keeps its own address and banks. The
[ALL-theft empty-pool caller](mission-generation.md#live-all-theft-generation) composes this
candidate before checking employer ownership, preserving a birth even without
an offer.

The invocation exposes the existing random/random31, extended-number/binary32,
land/occupied, resource, computer/system/account/bank operations above. Their
write scope is the new computer only. It adds these hosts:

| Host | Contract |
| --- | --- |
| company_size() -> integer | Captured requested company's size. |
| location_count() -> integer | Candidate host count, including the newborn location once declared. |
| location_address(index: integer) -> string | One-based candidate host insertion order. |
| location_index_address(index: integer) -> string | One-based traversal of the candidate address tree in node, left, right order. |
| world_date() -> integer | Captured game date, without advancing it. |
| file(address, title: string, type, size, encrypted, compressed: integer, version: number, software: integer) -> boolean | Insert through the new bank's first-free placement. Existing FileData bounds and binary32 version storage apply. Failed placement returns false without growing the bank, consuming an identity or dropping earlier files. |
| log(address: string, date: integer, source, owner: string, type, suspicious: integer, caption_key: string) -> nil | Append an independent visible/original pair to the new computer. Date is 0..UINT32_MAX. Resolve the producer-authorized no-argument caption in English into the existing raw access-log field; data2/3 remain null. |

No world/company declaration, existing-name lookup, person/financial mutation or
UI host exists. The map remains lazy, cached and validated. Mounted resource
paths and password-pool parsing stay in Lua. The default chooses
data/wordlist.txt; a replacement can use another bounded data/ key or an owned
Lua list. Module-time calls, missing required sources, invalid fields/text,
missing/wrong returned computers, duplicate names/addresses, exhausted limits,
provider errors and cancellation discard the complete candidate. Script limit
and cancellation categories survive the host boundary. There is no fallback.

The default preserves native placement/IP, normal-number truncation, security
thresholds/action, bank capacity, background file draw/placement order, paired
type-1 background logs with suspicion zero, and the final admin password draw.
Capacity and file count truncate the Linux x86 extended result.
[Boundary checks](../evidence/session-start-date.md#normal-draws-through-first-save)
exercise cases where binary32 would produce a larger bank or one more file.
It requests one admin account at security 1.
Only Government is untargetable. Failed file placement is deliberately ignored,
without growth. Native three-byte file prefixes become the short company name
when a zero-padded byte terminates the native name. Invalid UTF-8 prefixes and
overlong/colliding raw computer names reject under standalone storage integrity.
The existing world.computer.internal/world.company.name and access-log.file-access
catalog IDs own display text; filenames, account identities and source addresses
remain raw protocol values.

During full warm-up preparation, the selected ordinary-company and financial
initializers can call `create_internal_services(company: string) -> string`
with `internal-services-v1`. It is available once per company declared by
the caller. The factory returns its address and advances the private RNG
before the next constructor. Runtime v381 exposes the existing host to
these two phases. [Opening check](../../tests/financial_opening.py)

This API adds no saved fields, provider state or navigation policy. The execution
contract records the new VM surface. Default limits are 8 MiB heap, 1,000,000
instructions and 65,536 host calls. The
[native mapping](../evidence/all-file-theft.md#empty-pool-native-target-birth) and
[independent/default/custom checks](../../tests/internal_services_factory.py)
cover private creation, rollback and fresh-process inspection. The
[caller check](../../tests/all_theft_birth.py) covers live composition, current
account authority and saved opening. The
[paid Desktop journey](../evidence/all-file-theft.md#paid-desktop-continuation)
covers default/custom creation through ordinary low-security theft, delivery,
rewards and saved recurrence. Protected-source/mainframe/LAN journeys and native
runtime parity remain open.

#### Generated computer log sources

The default Internal Services, central-mainframe, generated LAN and mounted LAN
rules draw background log sources from `location_index_address`. The
[world name order](#world-name-order) reconstructs the tree from candidate
host insertion order using raw addresses. The full cohort
includes locations without computers, unlisted dial-up locations and the new
computer's location. The default Lua rule scales the log count and source-slot
draws. The same [constructor conversion](../evidence/ordinary-missions.md#scaled-constructor-file-and-log-draws)
applies to file types, suffixes, encryption and compression. Runtime v375
records the index query.
[Native constructor calls and traversal](../evidence/ordinary-missions.md#constructor-log-source-order)

<a id="world-name-order"></a>

Factories and compatibility sweeps use
[`hacker-elite:world.name-order`](../../packs/hacker-elite/src/game/world/name_order.lua)
for their name-index positions. The `plot-target-order-v1` and
`mission-target-order-v1` providers share the same Lua implementation.
This behavior requires `world-name-order-v1` and exports stateless
`run(count) -> nil`. `name_compare(left, right)` compares saved keys
bytewise by one-based index, and `visit(index)` must emit every captured
index once. The default visits the insertion tree in root-left-right order.

### Selected public-bank creation

Selected `hacker-elite:world.public-bank` requires `public-bank-v1`.
Its stateless `create(company: string) -> string` export returns the address of
one new type-8 computer for the exact captured company. The host requires a known
financial world. Its computer, location, resource and RNG bindings are scoped
to this operation. The three high-security bindings are shared with the
[mainframe factory](#selected-central-mainframe-creation).

| Host | Contract |
| --- | --- |
| `financial_bank(address: string, previous: integer) -> nil` | Append an empty canonical financial bank for the new type-8 computer with the supplied account-number cursor. |
| `password_challenge(address, password: string, difficulty: integer) -> nil` | Capture one administration password and its nonnegative difficulty for the new computer. |

The default uses the existing location and complex-password helpers. It draws
the account cursor between those operations. It captures the customer login,
administration password, voice and cypher requirements, Monitor and Proxy,
empty paired logs and known clean Revelation state. It returns an empty bank.
Banks belonging to one company can share a raw name, and each retains its own
address and account bank. [Financial missions](mission-generation.md#financial-generation-policy),
[financial opening](financial-world.md#financial-session-opening) and
[per-person records](financial-world.md#selected-per-person-financial-records)
use the same factory and publish its result with their parent candidate.
[Native evidence](../evidence/ordinary-missions.md#frame-user-offer-factory).

### Selected central-mainframe creation

`hacker-elite:world.central-mainframe` requires `central-mainframe-v1`.
Its stateless `create(company: string) -> string` export returns one fresh type-4
computer for an existing exact company. The default shares the location and
extended-number helpers in company_world.lua through ContentSet activation.
[prepareCentralMainframe](../../src/game/company_world.h) returns a private
ComputerCreation, without publishing live authority or grants. Existing hosts,
computers, records and unrelated world fields remain unchanged. Reuse and partial
creation reject. The returned computer must own a file bank and a known parent
requirement list, which may be explicitly empty under a replacement.

The adapter exposes the Internal Services factory's resource, numeric/RNG,
placement, computer/system/account/bank, company_size, location_count/address,
world_date, file and log operations. Writes remain limited to this invocation's
new computer. It additionally exposes:

| Host | Contract |
| --- | --- |
| challenges(address: string) -> nil | Capture one empty high-security requirement list on the new computer. Repetition rejects. |
| challenge(address, kind: string, security: integer) -> nil | Append password, voice or cypher to that captured list, with a unique kind and nonnegative signed-32 level. At most three rows; a cypher row requires known cypher difficulty. |
| cypher(address: string, difficulty: integer) -> nil | Capture one nonnegative signed-32 cypher difficulty; repetition rejects. |

These are declarative world facts. They do not request a screen, complete a
challenge, authenticate, increment the high-security score or invoke presentation.
The default captures password/voice at level 10 and leaves cypher unknown. A
replacement can change the rows, their order/levels and difficulty through the
same validated mechanism. `computer-revelation-v1` separately exposes the
created-computer-only observation; default mainframes capture clean zero, while
custom omission remains unknown.

The default preserves native placement/IP, normal-number truncation, company-size
security levels, background file draws/placement and paired type-1 background
logs with suspicion zero. Unlike the
ordinary Internal Services constructor, it always creates Monitor, Proxy and
Firewall in that order, makes the location unlisted and the computer private,
uses trace action 9, and generates a complex eight-byte admin password. The
password consumes a discarded pool draw, a retained pool draw, a mutation count
and ordered index/letter draws. Native numeric stores and sequencing are mapped
in [the evidence](../evidence/ordinary-missions.md#central-mainframe-construction).

The mainframe shares the Internal Services factory's
[log source index](#generated-computer-log-sources), bounded FileBank placement and
UTF-8/raw-name integrity rules.
Mainframes of the same company can share a raw name. Each birth requires a
different address and keeps its own files, security, logs and running state.
The raw computer name must fit the existing 63-byte bound; an overlong name or
invalid three-byte filename prefix rejects rather than truncating a new identity.
Failed file placement preserves the bank and counter, and the default ignores
the refusal as native code does. Resources remain mounted-data inputs chosen by
Lua. Display uses world.computer.mainframe, world.company.name and
access-log.file-access. Account identities, filenames and addresses stay raw.

A failed or cancelled constructor discards the whole candidate without
fallback.
The default budget is 8 MiB, one million instructions and 65536 host calls.
[Focused checks](../../tests/central_mainframe_factory.py) compare independent
native draw/numeric vectors, custom rows, rollback and fresh-process saved
inspection. [Live kind-8 generation](mission-generation.md#remove-computer-generation)
composes this candidate with its offer and authority. [Company generation](#selected-company-generation)
creates the initial ordinary-company mainframe before its LAN. [Captured target access](authentication.md#captured-mainframe-access)
uses the shared checked parent, connection and remote controllers.


### Mounted LAN definitions

`loadLanDefinitions` reads the mounted `data/lans/` members through the same
`Resources::Reader` that discovers their keys. The C++ decoder returns owned
headers, node rows, links, subnets and notes. It carries authored phone and
note bytes through the resource boundary and keeps the fractional anchors
from both ends of each link. [LAN View](authentication.md#external-lan-router)
draws the anchors from the saved topology. The
[retail LAN creation audit](../evidence/ordinary-missions.md#stock-creation-and-profile-loading)
traces kind-7 File Server fields to saved nodes. The inspected stock
generators and authored tag readers omit that kind. The decoder skips
unsupported authored node rows with a resource diagnostic. Skipped rows
take no node slot. References count the supported nodes in file order.

A new session visits those members after the initial offer attempts and
ordinary company official assignment, before warm-up. The selected
`hacker-elite:world.authored-lan` exports
`create(company, address, name: string, x, y: integer) -> nil` under
`authored-lan-opening-v1`, API 1 and `behaviors-v1`. The operation reserves the
declared address and position. The provider creates the company and its ordinary
facilities and stock history, assigns officers and builds the authored computer
at the reservation. Size, growth and alignment draw in that order and truncate
their extended results. The authored type-0x40 computer stays out of the kind-8
mission target pool. Its files, logs, security and LAN node credentials belong
to the first saved world. Restore uses that world without visiting the sources.

The default provider stages each modem's unlisted dial-up location as it builds
the node. Subsequent modem placements check those locations for occupancy.
The provider keeps a dial-up field that starts with `0` and contains at least
three bytes. Otherwise it draws ten random digits after placement.
A provider declaring `authored-main-server-security-v1` can import multiple
main servers. After declaring a server node, it calls
`lan_main_server_security(address, slot, password, password_level, voice_level)`
to supply the node's password and two requirement levels. Each main server in
a multi-server layout requires that data. The default provider draws the
password before the node's discovery threshold and keeps a single server's
existing computer-level challenge. After creating the nodes,
`lan_main_server_guards` assigns each server's declared lock references.

The provider reads zero-based node slots through `authored_node_count()`,
`authored_node_text(slot, field)` and `authored_node_value(slot, field)`. The
text fields are `kind` and `phone`. The integer fields are `x`, `y`, `security`,
`first`, `second` and `third`. It calls `authored_officials()` after creating
the company and its ordinary facilities. The provider supplies the discovery
threshold to `authored_link(address, slot, threshold)` for every slot from
zero through `authored_link_count() - 1`. That call retains the declared
endpoints, security and anchors. The bundled provider scales the node and wire
draws and takes the saved wire threshold at merge, as in
[generated LAN creation](#selected-lan-creation). `authored_annotations(address)`
applies the declared subnets and notes for routers, hubs, locks, modems, receivers,
terminals and fax printers. The note belongs to the node's status message.
Wired modem and terminal notes require their node password. Notes preserve
valid UTF-8 or convert legacy bytes to the corresponding Unicode code points.
The [save contract](sessions.md#saves-and-compatibility) defines their body versions.
The router starts discovered. The receiver's `first` and `second` assignments
hold whole GHz and tenths. On a receiver, `authored_node_value(slot, "frequency")`
returns its frequency in tenths of a GHz or `-1` if either component is out
of range. The default consumes no frequency draw. It retains an untunable
receiver's node, links and note and leaves its frequency absent from the save.

The opening skips malformed or unsupported members, occupied addresses and
duplicate company names. Computers can share a name. Each LAN keeps its
declared address, network and owning company through save and reopen.
A subnet row for a declared node must name an allowed slot in the same definition.
If that slot is missing, the opening skips the member before creating its company. It skips invalid link rows within an
otherwise usable member. Every valid link keeps its slot, anchors and difficulty,
including parallel links and links from a node to itself. The default provider draws one
threshold per row during cluster creation, then one per row during merge. The
graph requires at least one router. The first router in file order is the
ordinary dialling entry, and other routers are available through discovered
links. Providers with
`authored-main-server-security-v1` support multiple main servers. The graph
includes the retail sample's node kinds, plus isolation bridges, log servers,
fax printers, session key servers and radio nodes. If the selected provider
fails, startup discards its candidate.
[Native format and order](../evidence/ordinary-missions.md#mounted-lan-definitions)

### Plot-company startup

A new world with mounted resources runs the selected stateless
`hacker-elite:session.late-world-opening.prepare() -> nil` after ordinary
company officials are assigned. It requires `late-world-opening-v1`.
The bundled flow calls `import_mounted_lans()`, `create_plot_companies()`
and `prepare_log_banks()` in that order. Both birth commands must run once
before the log-bank command. A replacement may change the relative birth
order. Each command uses the same private candidate, including its RNG state.
An unavailable, omitted or repeated command rejects the candidate.

The plot-company command activates `hacker-elite:world.plot-companies`
with `plot-companies-v1`, API 1 and
`behaviors-v1`. Its stateless `initialize() -> nil` appends to the opening
candidate before warm-up. A restored world uses its saved companies, people,
computers, mailboxes and stocks without running the initializer.
The selected access-log preparer captures empty log banks on the late-created
computers that lack one before the first save. The selected actor-world rule
initializes the late-created mailbox actors before that save.

The provider calls `world()` and declares each new company with empty mailbox
and public host fields. It can place computers and terminals, call the selected
Internal Services, mainframe and LAN factories by company name, and initialize
the stock of its new companies. `retire_computer(address)` clears targetability
on a computer placed by this invocation. `mainframe_cypher(address, difficulty, security)`
appends a cypher to a new mainframe's captured admission list.

`person_count()`, `person_name(slot)`, `person_targetable(slot)` and
`person_status(slot)` expose the actor name tree in one-based preorder. The
provider chooses an eligible name or calls `create_person()` for a new ordinary
person. It calls `set_officer(company, role, name, retire)` with `director` or
`administrator` and an eligible status-zero person. Retirement immediately
changes the next eligibility check. `attach_mailbox(company, public, name)`
stages the untargetable actor at the new company's type-1 public server.
Selected factories, actor preparation and RNG stay on the private candidate.

The default creates ARC, Andromeda's ARC-affiliated terminal, Arunmor and
Darwin Research Associates in that order. ARC and Arunmor add a
600-difficulty cypher and retire both officers. Darwin draws officers after
its terminals and leaves the officers eligible. The first save retains these
facts through the existing company, computer and actor fields. The saved
terminal opens the [Andromeda bulletin](authentication.md#andromeda-bulletin).
Campaign dispatch remains open.
[Native constructors](../evidence/ordinary-missions.md#plot-company-opening)

### Selected LAN creation

`hacker-elite:world.lan` activates the selected stateless
`create(company: string) -> string` under lan-factory-v1, API 1 and behaviors-v1.
[prepareLanComputer](../../src/game/company_world.cpp) requires a captured
company and returns the checked world candidate and new address. The input
remains borrowed and unchanged.

The provider receives the [computer, security and file operations](#selected-internal-services-creation),
the mainframe challenge-list hosts, and `password_challenge(address, password, difficulty)`.
The graph operations write only to the computer emitted by this invocation.

```text
lan(address: string) -> nil
lan_node(address, kind: string, x, y, visibility, threshold, difficulty: integer,
         password: string) -> nil
lan_fax_note(address: string, node: integer, message_id: string) -> nil
lan_lock_state(address: string, node: integer, enabled, auxiliary: boolean) -> nil
lan_authentication(address: string, node: integer, password: string, password_level, cypher_level,
                   first_lock, second_lock, third_lock: integer) -> nil
lan_isolation_bridge(address: string, node, first_lock, second_lock: integer) -> nil
lan_main_server_guards(address: string, server, first_lock, second_lock, third_lock: integer) -> nil
lan_valid_subnet(address: string, node, subnet: integer) -> nil
lan_terminal_dial_up(address: string, terminal, modem: integer) -> nil
lan_radio_frequency(address: string, receiver, frequency: integer) -> nil
lan_terminal_radio(address: string, terminal, receiver: integer) -> nil
lan_dial_up(address: string, modem: integer, number: string, x, y: integer) -> nil
lan_link(address: string, from, to, visibility, threshold, difficulty: integer) -> nil
lan_anchored_link(address: string, from, to, visibility, threshold, difficulty: integer,
                   from_x, from_y, to_x, to_y: number) -> nil
```

Declare `lan-link-anchors-v1` with `lan-factory-v1` to call
`lan_anchored_link` during generation. The four fractions use the
number type and range from 0.0 to 1.0 inclusive. They are stored as
binary32 offsets relative to the endpoint node rectangles. The default anchors
the router entrance and the level-zero and level-one main-server exit at
opposing edge midpoints. The seven [level-zero layouts](../evidence/ordinary-missions.md#level-zero-node-positions-and-anchors)
use native coordinates and anchors for their 200-unit section. The six
[level-one layouts](../evidence/ordinary-missions.md#level-one-node-positions-and-anchors)
use the native local coordinates and ordered wire anchors for their
275- or 300-unit section. The [level-two layouts](../evidence/ordinary-missions.md#default-level-two-layouts)
and [upper-tier layouts](../evidence/ordinary-missions.md#default-level-three-and-four-layouts)
use the recovered section origins, joining wires and final pivots.
The provider turns anchors with their section and the whole graph.
The existing save fields
and LAN View apply the offsets to full lines and one-sided discovery markers.
[Native rotation and merge](../evidence/session-start-date.md#generated-lan-entrance-and-exit-anchors)

The bundled provider scales 31-bit draws for the top-level and nested
layout choices, the exit terminal, the radio clue terminal and the final
quarter-turn. [Native layout selection](../evidence/session-start-date.md#scaled-lan-layout-selection)
records the bounds and call order.

The bundled provider scales a 31-bit portable draw to 0–1023 for each
node or wire discovery threshold. The node keeps its threshold across
merges. Wires consume draws when created and merged, and the final draw
sets the saved threshold. [Native discovery draws](../evidence/ordinary-missions.md#scaled-lan-discovery-thresholds).

Nodes receive zero-based IDs in emission order. Kinds are router, hub, terminal,
main-server, authentication, lock, isolation-bridge, modem, radio-transmitter,
radio-receiver, log-server, fax-printer and session-key-server. Terminal, modem and log-server passwords are
node-local, with difficulties 75, 200 and 300 respectively.
Other kinds pass an empty password to `lan_node`. The main server uses the
computer's difficulty-500 password and ordered password/voice
requirements. An authentication server uses a node-local difficulty-150 password
and difficulty-180 cypher in that order. Authentication servers have three lock
slots and isolation bridges have two. Each slot takes a lock node ID or `-1`
for an empty slot. Each lock, authentication server and isolation bridge needs
its state operation once. Links keep their endpoint order. The topology validator
checks node state, visibility, and slot and endpoint references. `lan_valid_subnet` appends an allowed node ID to the target's subnet
list after both nodes have been emitted. An empty list allows any subnet.
One call to `lan_terminal_dial_up` attaches a modem reference to a terminal's
post-password status message. Both nodes must belong to the generated graph.
Each modem needs one unlisted dial-up location. Its address starts
with 0, is unique across hosts, and resolves to its owning LAN. The location
inherits the physical host's display identity. Missing numbers use ten scaled
decimal draws in reverse order, and valid authored numbers consume no digits.
A complete candidate has one new TYPE 0x40 computer with a topology, file
bank, paired-log bank and its associated modem locations.
Log servers expose the [physical LAN log bank](authentication.md#captured-lan-log-servers).
Runtime v304 adds that node and its permission role. Runtime v305 adds the two
[status nodes](authentication.md#captured-fax-printers-and-session-key-servers)
and `lan_fax_note`. Call it once after emitting the fax printer with a qualified
message ID authorized for the selected `world.lan` provider. The message takes no
arguments and can contain multiple lines. The save retains its lookup recipe.

One call to `lan_main_server_guards` attaches three ordered slots to the
main server. Each slot takes an emitted lock node ID from the same LAN or
`-1` for an empty slot. An enabled lock [gates the server](authentication.md#main-server-guard-locks)
regardless of its position in the network.

Each radio receiver needs one `lan_radio_frequency` call with a frequency in
tenths of a GHz between 1400 and 1809 inclusive. The default
[scales both frequency draws](../evidence/ordinary-missions.md#scaled-lan-radio-channels)
and reserves whole channels from 140 through 179 across the entire
generated LAN. Each `lan_terminal_radio` call
appends a distinct same-graph receiver to the terminal's post-password
status message. A terminal can list up to three. [Live receiver matching](authentication.md#lan-radio)
uses the saved frequencies.

The default supports all seven level-zero choices. Choice 0 uses four
terminals, choices 1, 2 and 4 use an authentication server and a lock, and
choice 3 uses an isolation bridge with opposing locks. Choice 5 adds a
subnet-restricted terminal. Choice 6 adds dial-up entry to a bridge layout.
Level one supports all six choices. Choice 3 puts a terminal clue before
the transmitter's lock. Choice 4 draws one of three protected terminals
to hold the clue after drawing the receiver frequency. Both routes use
one transmitter and receiver. Choice 5 hides the modem number on an
authenticated terminal.
Level two has four choices. The first draws level zero before level one and
links the two sections through cross-branch lock control. The second draws
level one before level zero, rotates the second section and draws a fresh
threshold for each of its links at the temporary merge. The third and fourth
draw three level-zero sections. Each section's
exit links to a guard lock. All three guards control the main server. The
two choices place their sections differently and use the same draw order.
Modem placement checks positions already picked by sections of the same
graph. The first two layouts give the main server a complex password and
scan difficulty 3. The other two use an easy password and scan difficulty 1.
Levels 3 and 4 use the same four choices. The first draws four sections in
series from levels one, zero, zero and one. It rotates and merges the
second and fourth sections before adding the main server.
The dial-up choice draws three level-one sections. The terminal at the
first exit gives the unlisted modem number. The authentication server at
the third exit controls the lock between that modem and the second
section. The main server follows the second section's exit.
The radio choice merges three level-one sections with a receiver at each
entrance and an authentication server at each exit. The shared transmitter reaches
the receivers on three frequencies listed together on a terminal.
Each branch's authentication server controls one of the main server's
three guard locks.
The last choice draws one level-zero and two level-one sections. It rotates
and merges the last section before placing the main server. The
three-receiver layout uses an easy main-server password
and scan difficulty 1. The other three use complex passwords and scan
difficulty 3.
Company sizes 40 and above select level 4.
Empty results may only return an unmodified world apart from RNG. Malformed emission, provider failures and
cancellation reject the entire candidate. A custom provider may return any
valid topology using the supported node kinds.

The default constructs the computer, discovers no internal nodes or links,
and retains the node and final link thresholds, private file-bank details,
background logs and administrator record. Body 69 covers the modem and dial-up
relationships. Bodies 70 through 74 cover terminal, authentication and lock,
isolation bridge, subnet and terminal dial-up note facts. Body 75 adds radio
nodes, receiver frequencies and terminal references. In level-one choice 4,
the transmitter is reachable from the entrance side once the wired path is
discovered. The selected clue terminal requires opening the lock. Body 76
adds the main server's guard references. Body 77 saves a terminal's ordered list of
two or three receivers. The native mappings cover
[choice 0 and the shared merge order](../evidence/ordinary-missions.md#four-terminal-lan-creation),
[the authentication layouts](../evidence/ordinary-missions.md#level-zero-lan-lock-layouts),
[the isolation bridge layout](../evidence/ordinary-missions.md#lan-isolation-bridge),
[the subnet layout](../evidence/ordinary-missions.md#lan-spoof-and-subnet-access),
[the modem layout](../evidence/ordinary-missions.md#generated-lan-modem),
[level-one guarded layouts](../evidence/ordinary-missions.md#level-one-guarded-lan-layouts),
[level-one radio layouts](../evidence/ordinary-missions.md#default-radio-layouts),
[the level-one terminal note](../evidence/ordinary-missions.md#level-one-terminal-dial-up-note),
[level-two layout composition](../evidence/ordinary-missions.md#default-level-two-layouts)
and [level-three and four layout composition](../evidence/ordinary-missions.md#default-level-three-and-four-layouts).
[Company generation](#selected-company-generation) calls the factory for the
initial ordinary-company LAN population. Existing captured worlds retain their
LANs and dial-up locations as saved.
