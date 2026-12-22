# Proxy Disable and security resets

<a id="ms8d3a1-native-recovery"></a>

## Native reference and scope

This read-only checkpoint completes the task, scheduler and reset recovery needed
before implementing Proxy Disable. It installs no rule, host API, task or screen.
The canonical social world exists after MS8d2b2; social jobs remain gated.

The responding project is `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, imported GOG Linux retail, x86:LE:32:default/gcc,
base 0x08048000, 6710 functions. Program Information reports SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Analysis is complete and idle. Read-only function responses retain revision
`1792877132011:770c9b27:4`, without unsaved changes. Manager doctor again reports
the basename/full-path mismatch; project info independently returns the exact
program path, and metadata/hash identify the executable. No native execution,
Ghidra mutation or transfer from another binary is involved.

### Task lifecycle and work

| Qualified function | Address | Contract |
| --- | --- | --- |
| ProxyDisable::ProxyDisable / Initialise | 0x080d7fe0 / 0x080d7230 | Construct idle phase 0; Initialise performs no additional work. |
| ProxyDisable::GoClick | 0x080d8080 | Capture the current endpoint, reset phase/work and calculate the first budget. |
| ProxyDisable::Tick | 0x080d7b20 | Visible-only work, endpoint retirement, two phases, partial disable and terminal delay. |
| ProxyDisable::CreateInterface / RemoveInterface / IsInterfaceVisible | 0x080d7780 / 0x080d7560 / 0x080d72b0 | Register/remove controls; title-button presence defines visibility. Removing controls changes no work or system state. |
| ProxyDisable::CloseClick / ProgressDraw | 0x080d8040 / 0x080d8290 | Remove the task; draw progress/caption. |
| TaskManager::Update / SvbCycle | 0x080dbbf0 / 0x0817b060 | Admit scheduler cycles after the existing strict timing/priority boundaries. |
| Security::NumSystems / GetSystem | 0x0811e0e0 / 0x0811e490 | Return array size and a nullable indexed system. |
| Security::IsRunning / IsRunning_Monitor | 0x0811e310 / 0x0811e3a0 | Any matching type with enabled true and bypassed false is running. Monitor is type 4. |
| SecuritySystem::Disable / Enable | 0x0811f630 / 0x0811f620 | Change enabled only; bypassed is separate. |

Go is available throughout the task. Clicking it enters phase 1, captures the
player's current remote-host bytes, clears work and sets required work to
NumSystems*50. It does not immediately change the existing caption or bar width.
This restarts a working or terminal task; it does not undo previously disabled
systems. Missing location/computer state asserts rather than inventing a target.

Tick returns before checking the endpoint or terminal deadline when its controls
are hidden. While visible, any phase greater than zero first compares the current
endpoint with the captured endpoint. A mismatch removes the task. Idle phase 0
does no work. This is an endpoint check, not an authentication requirement.

TaskManager uses the existing [CPU contract](task-cpu-policy.md)'s strict
greater-than-99-ms admission and CPU/10
cycle input. SvbCycle accumulates priority-weighted work and invokes Tick only
when accumulated work is strictly greater than one, passing its admitted units.
ProxyDisable ignores that units argument: each admitted visible phase-1/2 call
increments work by exactly one, not by units. The existing shared CPU policy
still controls admission; the new rule must not multiply this tool's work by the
CPU allocation a second time.

Phase 1 updates the bar to trunc(work/required*40). When work
is at least required, it enters phase 2, clears work and recomputes required as
the current NumSystems*100. It requests BeginTrace only if a Monitor is running.
No phase-2 work occurs in that same Tick. Phase 2 similarly advances one unit,
draws trunc(work/required*80+40), then on reaching the budget
visits every system in index order. Eligible systems are nonnull type 1, enabled
and unbypassed. A level no greater than the float tool version is disabled.
Higher levels set failure while preserving every successful disable. Non-Proxy,
already-disabled and bypassed systems are unchanged. No eligible Proxy is Success.
The budget includes all array slots, not only eligible Proxies. Standalone uses
a dense bounded vector; sparse native holes are not represented by that format.

Terminal phases are 3 Failed and 4 Success. They replace the progress caption and
store time(NULL)+2. A later visible Tick removes the task only when wall time is
strictly greater than that stored value. Close removes the task immediately in
any phase. Neither Close nor terminal removal calls ChangeSecurityCodes or
re-enables a system. Zero-system progress division and malformed native state
are not a portable rendering contract; semantic zero-budget handling and any
presentation guard must be stated explicitly by implementation.

Bar arithmetic loads integer work/required directly into x87, divides and
multiplies by the binary32 40/80 constants without an intervening binary32 store.
Phase 2 adds 40 before conversion. Control-word changes at 0x080d7c76 and
0x080d7d60 select truncation for the FISTP stores at 0x080d7c7c/0x080d7d66.
The decompiler's float casts and ROUND spelling do not establish float-only
arithmetic or round-to-nearest rendering.

Connection::BeginTrace 0x0811fe60 acts only if not already tracing and the target's
trace action is positive. It sets active/cursor without resetting the existing
connection trace deadline. Proxy work consumes no RNG and does not reset an
already active trace. The existing [trace/monitor contract](connection-tracing.md)
owns later scan, caught and action-mask behavior.

### Re-enablement and credentials

| Qualified function | Address | Contract |
| --- | --- | --- |
| Connection::Disconnect | 0x0811fff0 | End monitors, inspect exposed route accounts, invoke security-code changes and return home. |
| Agent::HasAccount | 0x08101b70 | Validate remembered Name/Password codes against the live bank and choose the lowest valid Security value. |
| Computer::ChangeSecurityCodes | 0x0810ac40 | Conditionally rotate accounts, then enable every nonnull system on all paths. |
| Computer::CheckForSecurityBreaches | 0x0810aec0 | Reset credentials/security when running-computer inspection finds disabled systems or supported breach evidence. |
| NotificationEvent::ScheduleStartingEvents / CheckForSecurityBreaches | 0x0816b5a0 / 0x0816cd70 | Initially register type 3 at the current date; sweep computers and recur from the prior event date +480 minutes. |
| Security::IsAnythingDisabled | 0x0811e230 | Any nonnull system with enabled false triggers the predicate, independently of bypassed. |
| NameGenerator::GenerateComplexPassword / GeneratePassword | 0x0813fe10 / 0x0813fd80 | Ordered password-pool and mutation draws. |

Disconnect's player path stops both monitors and computes
`counter = trace_cursor - trunc((route_size - 1) / 2)`. For counters from that
value down to zero it examines `route[route_size - counter - 1]`. Each valid
HasAccount result invokes ChangeSecurityCodes. The decrement at 0x08120352 is
confirmed in disassembly; the decompiler's increment is wrong. A negative initial
counter performs no account changes. An inactive trace alone does not suppress
the loop. A successful account-rotation return adds that address to the
Disconnected screen's lost-login list. Remembered code strings are not deleted;
they become stale when checked against the changed bank. Access-log mutation
and other disconnect consequences remain separate recovered mechanisms.

ChangeSecurityCodes handles TYPE 2 and TYPE 4 by replacing admin's Password.
For TYPE 0 it rotates admin, readwrite and readonly, in that order, only for the
social, criminal and academic fixed addresses. Bytes read at 0x081ae924 confirm
`653.76.235.432`, `785.234.87.124` and `443.65.765.2`. Each affected account must
exist or native asserts. It returns true for these account changes. All other
computer types/addresses return false, but still enable all nonnull systems.
Account names, security fields, IDs, personal data and bank order remain intact.
Enable does not clear bypassed. A standalone role-based mapping for custom
database addresses must be defined as an extension choice, not attributed to
these native literal comparisons.

For normal valid password pools, GenerateComplexPassword draws one pool word
for a length check and discards it, then draws another for the copied value.
The first length must be at most eight or native asserts. The copy is padded/
truncated through a nine-byte buffer with byte eight forced to zero. It draws
R(5), then that many pairs of R(8), R(26), writing 'a'+the second draw at the
first draw's byte index. The result ends at the first zero byte. Short words
therefore require the padded-buffer semantics; mutations after an earlier zero
may be invisible. Disassembly confirms both normal pool calls at 0x0813fe19 and
0x0813fe31, then the count/index/character calls at 0x0813fe58/6f/7d. Pool order,
the discarded draw and per-account generation order all affect later RNG.
The exceptional extra draw used by an assertion diagnostic is not a success path.
Both ordinary word selections sample the allocated extent and retry a vacant slot.
[Password array evidence](password-administration.md#internic-entry)

The breach sweep visits the native computer tree's converted array in order.
World::CreateComputer at 0x08170b00/0x08170c80 inserts by raw computer name,
not address. BTree<Computer*>::PutData 0x08172aa0 uses strcmp, taking the left
branch for less-than-or-equal keys. RecursiveConvertToDArray 0x0816d7e0 appends
the current node, then left subtree, then right subtree. This is tree preorder,
not alphabetic sorting. Saved standalone computer creation order can reconstruct
the supported tree; omitted native computers and different startup order still
prevent a full-world RNG equivalence claim. Reset iteration order must be
explicit because every changed account consumes password draws.
For a running computer, any disabled system triggers ChangeSecurityCodes even
without a suspicious log. Other branches inspect logs, deleted files, damage,
Revelation and consequences; they do not justify fabricating those world domains.
The callback schedules type 3 from its own prior run date plus eight game hours,
not from the frame's current date or tool completion. The existing scheduler's
strict due boundary, ordering and bounded passes apply. Connecting to a still
disabled target calls BeginTrace; Connection::Connect 0x08120520 does not
re-enable it. There is no universal immediate reset on reconnect.

### Standalone mapping and remaining implementation

This contract is mixed. Planned `org.hackerelite.base:tasks.proxy-disable` owns
work requirements, one-unit default advancement, version/eligibility checks,
semantic partial outcomes and trace requests. C++ owns the registry/task,
endpoint lifetime, visibility, controls, bar/caption preparation and terminal
presentation delay. English captions/tooltips belong in catalogs. No Lua UI
behavior or wall-clock gameplay API is needed.

Selected reset policy must own affected accounts, complex-password sources/
draws and breach cadence. C++ owns canonical RecordBank/security writes,
validated route-account observations and saved ordered event publication. The
existing world source is synchronous and captures opening-local references;
it cannot simply be retained for later password reads. Runtime resource access
needs an explicit lifetime-safe source. Paths and token parsing remain Lua-owned.
No alternate hardcoded C++ password pool or remembered-code deletion can supply
the missing bank changes.

Publication must keep SessionComputer security, SessionSecurity's derived
descriptions/active snapshot and WorldAuthentication's copied authority
consistent. Current matchesWorld deliberately rejects changed security/accounts.
Updating a detached description or only the canonical enabled flag is incomplete.
The mechanism must validate the captured computer/system identity, preflight
derived state and preserve current grants only when their authority remains valid.
Credential rotation must invalidate stale grants/candidates while preserving raw
personal records and durable IDs. Failed/stale/cancelled preparation must publish
neither partial flags, account values, RNG nor event phase. Successful partial
disable is a valid outcome and must not be rolled back as a script failure.

The implementation is split into selected work/system publication and selected
reset/schedule publication before the playable task. The latter needs a persisted
breach event in the existing ordered queue, known/missing restoration semantics,
default/custom recurring continuation and fresh-process/UI acceptance. The task,
UX timer and scan state remain transient. The exact public exports/hosts and any
schema/runtime version changes will be specified with those implementations;
none is active at this checkpoint. Broad legal/log/recovery consequences and
the current unsupported caught-action branches remain explicit work.

### Verification limits

Qualified native control flow, callers/callees, the disconnect decrement,
complex-password draw sites and special-address bytes were read from the pinned
program. Current C++ source was checked for authority copies, transaction owners,
saved security fields and the synchronous source lifetime. Documentation links,
anchors and diff checks validate this recovery-only slice. No build or gameplay
suite is needed because no implementation changed. Native task execution,
full startup/RNG, visual/audio, physical-input, other-OS and hosted-CI parity
remain unverified.

<a id="ms8d3a2a-selected-work-rule"></a>

## Selected work rule

Selected `org.hackerelite.base:tasks.proxy-disable` now provides stateless
required/advance exports under proxy-disable-v1. The [public API](../content/file-tools.md#security-disable-work-candidates)
specifies stage names, typed outcomes, captured-system hosts and bounds.
SecurityDisableRule returns owned work/outcome, trace-request and ordered disable
indices. It never changes a live system, account, saved record or RNG. Every
export activates the selected provider through ContentSet::activate in a fresh
VM; invalid/error/cancelled replacements never call a default rule.

The default maps the recovered Go/Tick work: all-system count*50/count*100
requirements, one work unit per call regardless of admitted units, a separate
analysis-ready result, running-Monitor trace requests and ordered eligible Proxy
disables. A high-level failure preserves lower-level indices in the returned
candidate. No eligible Proxy succeeds. Zero required work still needs one call;
the native bar's zero division is not part of this rule. Tool version remains
binary32, compared against captured integer levels without rounding the level
to binary32 first.

The host validates invocation phase, signed-32 work, finite version, captured
indices and one typed result. It does not choose budgets, work increments,
version thresholds, eligible types or completion from arithmetic. Replacements
can return early or delayed outcomes and choose different systems, trace requests
or work consumption. Disable/trace candidates during progress or analysis are
explicit custom extensions; the default follows native phase timing. Stage/result
shape is a mechanism constraint: ready belongs to analysis, succeeded/failed to
disabling. No bank/resource/RNG/navigation/presentation host exists. Queries and
declarations reject after publish, and the owner retires after provider failure
or observed cancellation without exposing private script messages.

Base 0.155.0/runtime org.hackerelite.lua-5.5.1.v149 add one module/behavior and two
exports, for 32 behaviors/65 exports, all null state schemas and 34 declared
runtime pack files. English remains 1,282 entries with unchanged bytes; body 18,
numeric patches and provider-state persistence are unchanged. Resolved gameplay
SHA-256 is `436017473237c3d2decd1e6fb667b64816991c5a313bad18eb1d5fbe7ed02b85`.
Known saved world facts remain data; live future tool calls use the active
selection, and old fingerprints remain diagnostic.

### Local checks

This changes the new rule API, without a live consumer. Selected macOS commands:

```sh
cmake --build --preset dev --target proxy-disable-contract hacker-elite-pack-probe behavior-lifecycle gameplay-pack-contract -j 4
ctest --preset dev -R '^(proxy-disable-contract|behavior-selection|behavior-lifecycle|gameplay-pack-contract)$' --output-on-failure -j 2
```

The four selected checks pass. The Proxy owner makes 1,764 independent native
work/trace/partial comparisons across empty, single, mixed and maximum system lists, both stages,
zero/normal/maximum native budgets, crossing work, zero/large admitted units,
fractional grades and immediately adjacent binary32 version boundaries. It also
checks all 65 allowed system counts and an explicit higher-grade failure retaining
a lower-grade disable. Captured inputs remain unchanged.

Custom rules change budgets, consume units, disable a different system type below
its level, request tracing and return semantic failure/ready without C++ policy
fallback. Early, held-progress and fresh-VM providers check selected outcome and
lifetime semantics. Invalid feature/schema/signature/extra export/no-gameplay,
module-time or required-export hosts, missing/duplicate/wrong-stage results,
work/index bounds, duplicate indices, post-publish calls, late errors, unavailable
RNG/bank/UX, exhaustion and cancellation all reject. Healthy owners survive bad
caller inputs; clearing a cancellation token cannot revive an observed owner.

The owner passes again after eliminating duplicate zero-budget matrix cases;
the other three passing checks retain unchanged inputs. Python/JSON syntax, exact
dependency-pin changes, unchanged English bytes, manifest counts, local links
and the complete diff are checked separately.

Canonical/derived system publication, credential resets, saved breach recurrence
and the task/UI remain unimplemented. A returned disable index does not establish
a saved or playable consequence. No native process, visual/audio, physical-input,
other-OS or hosted-CI parity is claimed.

<a id="ms8d3a2b-consistent-system-publication"></a>

## Consistent system publication

C++ GameSession::prepareSystemDisable consumes captured indices and a semantic
trace request from the selected tool result. It extends the existing
SessionSecurityChange rather than adding a parallel world/publication owner.
It does not choose eligible types/levels, infer completion or reject a valid
partial failed result. [The public contract](../content/security.md#checked-system-disable-publication)
defines index scope, mapping restrictions, cancellation and lifetimes.

The current target must have canonical computer facts and a supported live
security context. A committed login is not required by native GoClick and is not
required here. The selected description's count/type/level/enabled values must
map to the canonical list. Preparation copies the world, clears the requested
enabled values and re-describes through selected world.security. New values must
retain identity and trace metadata and reflect the canonical enabled flags.
Unsupported shape/metadata transformations or ignored flags reject. Runtime
bypasses remain separate and are preserved in the active description, without
being written into the canonical saved fields.

Preparation then evaluates trace-request or systems-changed against the new
description and the same selected-account route observations used by normal
security updates. The account-observation loop is shared, retaining order,
minimum valid Security selection and private-error suppression. Caught outcomes
remain unsupported by this operation. The complete before-record, session/access/
security epochs and request cancellation guard the returned preview. Canonical
facts and RNG remain unchanged before checked commit. Actual selected-provider
failures retain the existing rule-retirement/revoked-authority semantics. An
explicit preflight save can advance only generation. Observed request cancellation
cannot be cleared to revive a command.

Commit updates canonical enabled flags in place, swaps the prepared derived
description/connection snapshot and adopts prepared canonical authentication
facts. It does not replace the SessionState, computer or borrowed Record/FileBank
addresses. Credentials, metadata, personal fields, IDs/order and the access epoch
are unchanged, so valid grants and active password targets survive. The security
epoch advances, rejecting older security/login preparations. Unapproved external
account/security/metadata changes still fail matchesWorld; no invalidation guard
is removed. The private authority-adoption mechanism is callable only by the
checked C++ session owner and adds no Lua mutation host.

Base 0.156.0/runtime org.hackerelite.lua-5.5.1.v150 require world-security-v6,
retaining its five exports/hosts. v5 requirements reject. The new semantic event
names are standalone API choices. Default trace-request follows recovered
Connection::BeginTrace 0x0811fe60: action must be positive, active tracing is
retained, and an inactive request starts cursor zero without resetting the saved
connection deadline. It applies no second Monitor predicate. Default systems-changed
retains trace/monitor progress for normal later Update processing. Neither event
dispatches world work or draws RNG by default. Replacements can suppress tracing
or produce other valid state/RNG outcomes without fallback.

No provider/export count, numeric patch, catalog or storage-format change is
needed: there are 32 behaviors, 65 exports, null schemas, 34 declared runtime pack
files and the same 1,282 English messages/bytes. Existing body 18 already stores
canonical enabled flags. Resolved gameplay SHA-256 is
`07b99df4488d2ece8d239c6e6fbf8c74dbe2ffa20644dbfddf620c99cd9460d1`.
No account rotation, implicit save, reset event, task/window or social generator
is added. Those later dependencies remain required before the playable tool.

### Local checks

The selected macOS commands cover the new transaction, changed shared security
events, copied authority and affected password/record consumers:

```sh
cmake --build --preset dev --target session-system-security-contract world-security-contract session-security-contract world-authentication-contract password-task-contract academic-edit-contract hacker-elite-pack-probe behavior-lifecycle gameplay-pack-contract -j 4
ctest --preset dev -R '^(session-system-security-contract|world-security-contract|session-security-contract|world-authentication-contract|password-task-contract|academic-edit-contract|behavior-selection|behavior-lifecycle|gameplay-pack-contract)$' --output-on-failure -j 2
ctest --preset dev -R '^session-system-security-contract$' --output-on-failure
```

Eight affected checks pass in the group. The new owner initially used a
security-only update while events were due; after switching its fixture to the
normal prepared world-update entry point, it passes. Its final rerun also checks
Guest authorization isolation. The other eight passing inputs are unchanged.

Default tests consume actual selected analysis/partial-disable results, retaining
lower-level disables on semantic failure. They check unchanged deadlines/cursor/
RNG, valid readwrite access and continued denial of logs, stale security/login
commands, complete preview/live records, stable bank pointers and no implicit
save. Explicit saves retain flags, records and authority after reopening. The
password-task owner now changes a canonical system while cracking, then completes
and authenticates the captured unchanged credential. Pure security tests verify
trace requests without a Monitor, action-zero refusal, active-trace preservation,
unchanged RNG and no systems-changed progress. Retired v5 rejects separately.

Custom tool results disable a different system type and request tracing without
a Monitor. Custom security suppresses that request, preserves transient bypasses
or stages RNG; discarded/repeated preparations do not double-consume it. Normal
Monitor scans observe the new disabled flag and later start tracing. Raw person
fields, accounts and IDs remain intact. Guest work succeeds without publishing a
login or promoting remembered codes to record-read access.

Complete-world guards reject changed date, RNG, funds, account/data records,
system identity/flags, codes, route and social role. Duplicate/out-of-range
indices, unsupported adapter targets, inactive/foreign/moved/consumed commands,
reset and cancellation reject. Errors after flag staging, invalid re-description
shape/metadata and ignored flags publish no partial canonical state/RNG.
The fresh process selects a broken Proxy provider, restores without activating
it, checks unchanged saved RNG/fields/flags, rebuilds authentication and confirms
that reconnecting to a disabled system traces rather than re-enabling it. Profile
bytes and modification times stay unchanged during those read-only inspections.

Python/JSON syntax, manifest/runtime identity, exact dependency/feature migrations,
unchanged English bytes, local links/anchors and the complete diff are checked.
These are synthetic C++ rule/transaction tests. No installed tool UI, native
executable, full startup/RNG, physical input, retail-font raster, audible,
other-OS or hosted-CI parity is established. Credential/reset recurrence and the
paid social journey remain separate acceptance requirements.

<a id="ms8d3a3a-selected-reset-candidates"></a>

## Selected reset candidates

This checkpoint implements selected policy candidates only, not live resets or
the saved breach event. The same exact project/program, language/compiler/base,
imported SHA-256 and analyzed-idle state above were checked again. Read-only
ChangeSecurityCodes 0x0810ac40 and GenerateComplexPassword 0x0813fe10 retain
revision 1792877132011:770c9b27:4 with no unsaved changes. Account order, unconditional
system enable and discarded/copied word plus mutation draws match the recovery.
The manager basename/full-path diagnostic remains independently resolved by
get_project_info and imported Program Information, without changing Ghidra.

### Mapping and supported scope

`org.hackerelite.base:world.security-reset` under security-reset-v1 owns sweep,
disconnect(cursor) and next_deadline(date,initial). The base Lua provider owns
account sets, data/wordlist.txt selection/parsing, lazy pool loading, byte-buffer
passwords and conditional RNG, raw-name tree construction/preorder, exposed-route
selection and initial/eight-hour dates. The password pool retains its final token,
as recovered in World constructors 0x08171c30/0x081715f0 and CreatePassword
0x08170990. Both word selections retry vacant slots in blocks of 100. The
scheduled reset checks compare the final RNG across successive sweeps. The
disconnect vector uses a 256-hop route and a one-word pool to exercise the
retry budget. Company-name pools have separate final-token consumption rules.

Sweep reconstructs BTree insertion using raw computer names in captured creation
order, strcmp <=0 going left, then visits current/left/right. It resets a running
computer once when any captured system is disabled. Disconnect visits the
recovered cursor-minus-half-route range in reverse route-index order and uses
captured valid account levels, without a tracing-active predicate. Default account
sets and byte mutations follow the native recovery above. The semantic lost-login
result is independent of UI and does not remove remembered code strings.

The canonical standalone model has concrete system arrays and at most 256 unique
route hosts, so native nullable system slots/repeated-host reauthentication are
not synthesized. Role-based academic/social reset selection at custom addresses
is a deliberate extension to the native three literal addresses. Offline
repair/news/Revelation remains unsupported and fails explicitly. An overlong
discarded password, embedded-NUL pool, missing required account or invalid final
UTF-8 rejects. Full native world ordering, omitted startup draws, libc RNG and
damage/legal/log effects remain outside parity claims.

C++ SecurityResetRule uses ContentSet::activate for each fresh invocation. It
validates captured identities and bounds, translates account positions to stable
uint64 record IDs, and returns owned password/enable/lost-login/RNG candidates.
Already-enabled read-only adapter systems are confirmed no-ops. Actual writes
to read-only facts reject. The source/facts are borrowed for one synchronous
call; no callback or Lua heap survives. Resource-key limits/cache and staged
RNG are mechanisms; C++ contains no account-selection, password pool or cadence
fallback. [The public API](../content/security.md#selected-security-reset-candidates)
defines host types, limits, scopes and failure semantics as standalone choices.

Base 0.157.0/runtime org.hackerelite.lua-5.5.1.v151 add one provider/three exports,
for 33 behaviors, 68 exports, null schemas and 35 declared runtime files.
Body 18 and all 1,282 English messages/bytes are unchanged. Resolved gameplay
SHA-256 is `396bc20cb7212c4d61a1e380942b41edb0ed5137c22fd7a1991cbb2d39180f68`.
There is no live consumer, implicit save or new persistent field in this slice.
Runtime source ownership, atomic bank/security/authentication publication and
saved ordered recurrence remain MS8d3a3b/c, before playable Proxy Disable.

### Local checks

The selected macOS commands were:

```sh
cmake --build --preset dev --target security-reset-contract company-world-contract hacker-elite-pack-probe behavior-lifecycle gameplay-pack-contract -j4
cmake --build --preset dev --target security-reset-contract -j4
ctest --preset dev -R '^(security-reset-contract|company-world-contract|behavior-selection|behavior-lifecycle|gameplay-pack-contract)$' --output-on-failure -j2
```

All five checks pass. The owner compares 344 independently calculated vectors
covering first/copied word distinction, mutation bytes/draws, three-account
ordering, types 2/4, every cursor for route sizes 2..8, skipped accounts, raw-name
tree preorder/equal/UTF-8 keys, empty worlds and no-op paths. A 256-computer,
64-system case passes the manifest budgets. IDs above INT64_MAX retain their
captured identity; enable candidates leave bypasses and inputs unchanged.

Separate replacements change passwords/account selection, system type, fixed-range
RNG, lost-login outcomes, resource paths and cadence without native fallback.
Role extensions are checked separately from native address vectors. Fresh VMs,
module/invocation scope, read-only writes, unknown logged-in targets, missing
accounts, malformed returns/deadlines, resource paths/size/cache limits,
duplicate/out-of-range declarations, prohibited UI/bank hosts, budgets,
source exceptions and pre/during-read cancellation reject as intended. Observed
cancellation cannot revive; private diagnostics and resource callbacks do not
escape the query lifetime.

The company owner also confirms alternate name-source paths and Lua-owned name
lists with no C++ pool or hidden RNG. Saved generated company identities survive
a fresh process without resource access or writes. Eighty-five existing test
files have exact dependency-only 0.156.0-to-0.157.0 edits. Python/JSON syntax,
manifest/runtime counts, unchanged catalog bytes, local links/anchors and the
complete diff are checked. The final reset target rebuild removes a new test
range-loop copy warning; existing contactTerms initializer warnings are unchanged.

These are synthetic policy/selection tests. They establish no live credential
publication, invalidated access/password work, saved breach queue, recurring
reset/save/reload/UI acceptance, native execution, retail-font/input/audio,
other-OS or hosted-CI parity.

<a id="ms8d3a3b2-checked-reset-integration"></a>

## Checked reset integration

This checkpoint connects the selected reset policy to C++ session publication.
It retains base 0.157.0/runtime v151, 33 behaviors/68 exports, null schemas,
body 18, English bytes and resolved gameplay SHA-256
`396bc20cb7212c4d61a1e380942b41edb0ed5137c22fd7a1991cbb2d39180f68`.
No Lua host/signature or numeric patch is added. The saved breach event remains
MS8d3a3c; this is not recurring reset/save/reload/UI acceptance.

### Additional native caller checks

The responding project still reports exact /Linux/uplink.bin.x86 in Uplink.
Read-only function bundles retain x86:LE:32:default and revision
1792877132011:770c9b27:4 with no unsaved changes. These caller findings supplement
the imported identity and reset recovery above:

| Qualified function | Address | Ordering |
| --- | --- | --- |
| LinksScreenInterface::AfterPhoneDialler | 0x080a1200 | Disconnect, Reset, add the destination, Connect, then run the new location. |
| WorldMapInterface::ConnectClick | 0x08086ed0 | When already connected, Disconnect/Reset before the home location/screen. |
| HUDInterface::CloseGame | 0x0806c7a0 | Disconnect/Reset and return home before App::SaveGame and menu replacement. |
| Connection::Connect | 0x08120520 | Initialize cursor/active/deadline; disabled target systems can start tracing. It does not itself call Disconnect. |

Connection::Disconnect's callers also include caught-hack handling. The existing
decrement/cursor/account/ChangeSecurityCodes recovery supplies the reset order;
new caller reads do not establish the omitted log, legal or damage consequences.
No Ghidra annotations, binary execution or other-variant transfer is involved.

### C++ ownership and publication

prepareSession accepts an optional retained Resources::Reader and gives it to
SessionSecurity. Frontend passes the selected mount for creation and restore.
Borrowed CompanyWorldSource callbacks remain opening-only. The runtime callback
borrows its owner synchronously; the retained Reader owns the mount, not a local
mask/failure capture. A default reset requesting absent bytes rejects; a custom
reset can operate without a resource source. Opening known state instantiates
only the reset declaration and does not activate its Lua module.

SessionSecurity captures canonical computers in saved creation order, projects
Password-bearing records to stable IDs/names, and supplies raw roles/type/running/
systems. Sweep does not invent omitted initialized nodes in that name tree.
Disconnect appends supported read-only adapter observations for route addresses.
Some adapters have no modeled raw name. An empty captured name is allowed only
for a read-only disconnect observation; name getters/comparisons reject it.
Default account/type/enable paths can confirm a no-op without inventing that name.
Sweep still requires known names; mutable adapters and unresolved selected
logged-in targets remain unsupported.

GameSession::prepareSecurityReset stages a sweep in SessionSecurityChange.
Connection replacement first stages the exposed-account reset with the old
cursor, then evaluates the destination against post-reset authentication and
descriptions. Both use candidate RNG. A rejected destination still includes the
old disconnect before returning home. Caught return uses the updated cursor/RNG
before trace teardown and recipient dispatch. Logoff saves the corresponding
reset/disconnected candidate before retiring the live session; a failed save
leaves the old world/grant intact. Restore does not replay a disconnect reset.

Canonical flags, changed RecordBanks, selected derived descriptions, authentication
copy, trace binding and RNG publish together after full-record/epoch/cancellation
guards. An explicit preflight save may advance generation. Foreign, stale, moved,
consumed, cancelled or failed preparations publish nothing. Record/host/computer/
FileBank objects stay in place; IDs/order/next ID and unrelated fields survive.
Descriptions must match canonical count/type/level/enabled values before and
after, preserve metadata, and retain the current transient bypass flags.

An actual credential change at the current endpoint retires its standalone
access/password-target epoch. This is a deliberate C++ lifetime guard, not a
claim that native ChangeSecurityCodes forces a logout screen. Unrelated targets
and flag-only changes preserve a valid grant. Remembered strings remain; selected
authentication makes old codes stale. Old Password Breaker work cannot publish
the captured old password or RNG after retirement. Semantic lost-login addresses
are available during C++ preflight; their native screen presentation is still
separate work. [The API](../content/security.md#checked-reset-publication) defines
these lifetime and publication choices independently of native account policy.

### Focused verification

The selected macOS build covers the new transaction, shared security/authentication
consumers and the production Frontend binding:

```sh
cmake --build --preset dev --target session-security-reset-contract session-system-security-contract session-security-contract world-authentication-contract password-task-contract academic-edit-contract hacker-elite -j4
ctest --preset dev -R '^(session-security-reset-contract|session-system-security-contract|session-security-contract|world-authentication-contract|password-task-contract|academic-edit-contract)$' --output-on-failure -j2
cmake --build --preset dev --target session-security-reset-contract session-security-contract password-task-contract security-reset-contract hacker-elite -j4
ctest --preset dev -R '^(session-security-reset-contract|session-security-contract|password-task-contract|security-reset-contract)$' --output-on-failure -j2
```

Four owner checks pass initially. The password-task and session-security checks
exposed missing raw adapter names; after representing those observations as
unknown, both pass. The pure rule and new transaction checks also pass. The
first new-driver build omitted the existing locale argument; the corrected driver
and application build pass. Only pre-existing contactTerms initializer warnings
remain. Additional work/bypass/multiple-bank guards are checked by the focused
owner rerun recorded below.

The owner compares default and alternate-pool password/RNG fields against the
independent Python reference, separately from custom account/content/system/RNG
policy. It checks three-account role reset, inactive-trace disconnect, redial,
caught trace-then-password draw order, post-reset authentication, unchanged codes,
stable banks/IDs/personal fields, target-scope retirement, unrelated grants,
cancel/stale/foreign/move/reset guards, source/description/rule errors and explicit
save/no-implicit-save behavior. Logoff covers failed-save retry. A fresh process
selects a broken reset module, restores saved fields/RNG without activation or
writes, and authenticates the saved new credential while rejecting the old one.
The pure rule retains its 344 independent vectors and explicitly rejects unknown
adapter name reads/comparisons while accepting the confirmed disconnect no-op.

Paid Desktop journeys are checked separately because the shared connection path
now resets credentials. Their fixture passes the same retained mounted Reader as
Frontend, including fresh-process and continuation sessions:

```sh
cmake --build --preset dev --target mission-journey-contract -j4
ctest --preset dev -R '^(mission-journey-contract|deletion-mission-journey-contract|encrypted-mission-journey-contract|academic-mission-journey-contract)$' --output-on-failure -j2
```

These checks use synthetic assets and selected default/custom rules. They do not
establish native execution, full startup/RNG equivalence, physical input,
retail-font/audio, other-OS or hosted-CI parity. Saved reset recurrence and the
playable Proxy/social journey remain unfinished.

All four affected paid journeys pass: encrypted 295.68 s, academic 349.05 s,
deletion 180.17 s and basic file 180.47 s, including their default/custom and
fresh-process continuation cases. Their passing inputs were not changed again.
The final owner rerun additionally checks two canonical banks against independent
name-tree/password/RNG expectations, active old cracking retirement, transient
bypass retention and exact complete saved records after structural disconnected
restore. It passes in 9.22 s:

```sh
cmake --build --preset dev --target session-security-reset-contract -j4
ctest --preset dev -R '^session-security-reset-contract$' --output-on-failure
```

Seven unique core checks and all four paid journey checks pass. Changed Python
syntax, unchanged pack/runtime/catalog inputs, local documentation links/anchors
and the complete diff are checked. No saved breach event or lost-login screen is
claimed by this transaction checkpoint.

<a id="ms8d3a3c-saved-breach-recurrence"></a>

## Saved breach recurrence

### Native contract and ownership

Read-only recovery again identifies project Uplink, program
`/Linux/uplink.bin.x86`, x86:LE:32:default, revision
`1792877132011:770c9b27:4`, without unsaved changes. The imported executable
identity is recorded at the start of this evidence record. No native execution,
annotation or program mutation was performed.

NotificationEvent::ScheduleStartingEvents 0x0816b5a0 registers types 1, 2, 3, 4,
5 monthly, 6, 7 monthly, 8 and 9 in that order. The supported subset starts
generation, breach checking, expiry and interest at the current date, in types
2/3/8/9 order. NotificationEvent::CheckForSecurityBreaches 0x0816cd70 visits the
converted computer tree and inserts type 3 at its prior event date plus 480
minutes. These are native recovery results, not claims about omitted callbacks
or whole-world startup equivalence.

The existing selected `org.hackerelite.base:world.security-reset` exports own
sweep/account/password/resource/RNG decisions and next_deadline. C++
SessionSecurity owns admission, persistence, stable insertion order, atomic
publication and access lifetime. No new Lua binding or UX behavior is added.
Body 19 admits security-reset in the existing saved kind/date/sequence shape;
body 18 rejects that tag. There is no second deadline or provider-state field.

Pure bodies 1..18 decoding executes no rule and changes no RNG or storage.
prepareWorldSchedule fills only absent kinds. New worlds pass initial=true in
the supported native order. Missing restored reset phases pass initial=false,
giving current date plus eight hours under the default. Known pending/overdue
dates retain their insertion IDs across provider changes, even if the selected
reset module cannot activate. Missing phases are unprepared, not an opt-out.

The existing shared gate processes trace before mail and events. Reset callbacks
see preceding callbacks' candidate facts/RNG and recur from event.date, including
the fast-clock head alias. Strictly due prefix, stable equal-date insertion and
the two-pass bound remain. Large jumps leave overdue successors for later
admission. Connected and home updates publish banks, flags, descriptions,
authentication, trace/RNG, recipient effects and queue together. The publication
reuses the existing complete-world guard. Failed sweeps, cadence or later
callbacks publish nothing; callback diagnostics omit private script bodies and
retain the failing rule owner's retirement semantics, without fallback.

### Focused verification

The selected local macOS commands cover the changed codec, queue and security
owners, plus consumers of the shared clock and callback transaction:

```sh
cmake --build --preset dev --target session-record-contract hacker-elite-session-probe hacker-elite-pack-probe session-clock-contract mission-generation-contract mission-expiry-contract recurring-interest-contract session-system-security-contract session-security-reset-contract -j4
ctest --preset dev -R '^(session-record-contract|session-record-probe|session-clock-contract|mission-generation-contract|mission-expiry-contract|recurring-interest-contract|session-system-security-contract|session-security-reset-contract|security-reset-schedule-contract)$' --output-on-failure -j2
cmake --build --preset dev --target session-storage-contract hacker-elite-session-storage-probe -j4
ctest --preset dev -R '^(session-storage-contract|session-storage-probe)$' --output-on-failure -j1
```

All nine checks pass after fixture and callback-diagnostic corrections. Existing
generation/expiry transaction fixtures now explicitly retain a distant known
reset phase. The clock fixture admits startup callbacks before testing later
fast steps. Monthly-interest checks still cross all six default/custom saved
loan boundaries and the live UI boundary; their step budgets now include each
eight-hour head. They also dispatch intervening callbacks before reaching the
failed-interest boundary. This preserves their assertions rather than omitting
the new event. The recurring-interest check passes in 450.03 seconds.

The reset schedule owner compares three repeated default/custom outcomes against
independent Python password/RNG expectations and complete expected records. It
checks startup order, missing/known phases, broken-module nonactivation, equality,
the shared gate, discard/stale publication, bank identity, derived flags, two-pass
large jumps and sweep/cadence/downstream rollback. A separate process continues
known saved phases under changed active cadence and seeds a genuinely framed
body-18 partial queue without writing storage. Codec checks cover the new tag,
duplicate kinds, body-18 rejection and unchanged old decoding.
Storage verification also updates current-body assertions and the unsupported
version to 20, retaining authored body-18 migration inputs and slot-recovery
checks. Both storage checks pass, including the CLI matrix in 144.33 seconds,
for eleven unique core checks.

The application and journey driver build. Desktop journeys are checked separately
because reset events share clock/security/connection owners with paid missions:

```sh
cmake --build --preset dev --target hacker-elite mission-journey-contract -j4
ctest --preset dev -R '^(security-reset-journey-contract|mission-journey-contract|deletion-mission-journey-contract|encrypted-mission-journey-contract|academic-mission-journey-contract)$' --output-on-failure -j2
ctest --preset dev -R '^security-reset-journey-contract$' --output-on-failure
```

All four affected paid checks pass: encrypted 962.00 s, academic 1077.55 s,
deletion 328.00 s and basic file 297.84 s. Each includes default/custom and
fresh-process cases. Their passing paths are unchanged by the reset-only fixture
correction below.

The first new reset journey lacked a saved target link, so its map control did
not exist. The corrected fixture supplies that known link before opening Desktop.
The corrected reset check passes in 222.04 seconds. The scenario uses the link
and a synthetic canonical disable as setup, then observes repeated selected
resets through real saved-code, rejected-login, Password Breaker and accepted-login
controls. Default and custom providers each cross two live boundaries, save the
complete record, reopen without phase/RNG changes and cross a third boundary
through the same controls without writing storage. The custom rule changes both
password policy and cadence; the default uses the recovered reset algorithm with
a synthetic 256-word resource. This completes sixteen unique focused checks.
The playable Proxy Disable tool remains separate. Native execution, physical input,
retail-font/audio, full startup/RNG and other-OS/hosted-CI parity remain unchecked.
Changed Python syntax, local documentation links/anchors, unchanged pack/catalog/VM
inputs and the complete diff are checked. Lost-login presentation, offline repair
and general legal/log effects remain unsupported.

<a id="ms8d3b1-canonical-task-and-window"></a>

## Canonical task and window

### Rechecked controls and native state

The responding project remains Uplink, program `/Linux/uplink.bin.x86`,
x86:LE:32:default/gcc, base 0x08048000 and 6710 functions. Imported identity is
the GOG retail executable recorded above, SHA-256
ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d. Read-only
responses retain revision 1792877132011:770c9b27:4, without unsaved changes.
No annotation, binary mutation or native execution was performed.

CreateInterface 0x080d7780 registers these task-instance control names:

| Control | Native bounds | Behavior |
| --- | --- | --- |
| proxydisable_title | 265,422,20,15 | software/go.tif, GoClick. |
| proxydisable_border | 285,422,120,15 | BorderDraw, null Up/Down/Move callbacks. |
| proxydisable_progress | 285,423,0,13 | Proxy Disable caption, ProgressDraw, null Up/Down/Move callbacks. |
| proxydisable_close | 405,423,13,13 | close/close_h/close_c images, CloseClick. |

ProgressDraw 0x080d8290 uses binary32 width/100, doubles it for highlighted
drawing and draws RGBA 0,1.5-value,value,0.6 with white font-5 text at x+5 and
y+3+height/2. BorderDraw 0x080d8450 uses the same normal/hover/press palettes
already used by the file-tool mechanism. Its outline appears only for hover or
press. EclRegisterButtonCallbacks 0x08179580 passes nulls to the three setters
at 0x08176f70/80/90, which directly store them. EclDrawButton 0x08179350 reads
the named current-click/current-highlight flags through 0x08177ed0/0x08177f00.
button_highlight 0x080538b0 is the pointer callback that requests highlight and
tooltip. The passive bar/border therefore have no pointer hover/press effect;
the palette branches alone do not establish such interaction.

GoClick 0x080d8080 and Tick 0x080d7b20 again confirm the earlier two-stage,
visible-only work contract. Go does not reset the current caption/bar. Phase 1
finishes its 40-unit display before clearing work and entering phase 2. Partial
disables survive an overall Failed result. Terminal captions use
EclRegisterCaptionChange; terminal retirement is a later visible admitted Tick
with time(NULL) strictly greater than completion time plus two seconds. Hidden
views defer endpoint and timer checks. Close/terminal removal do not reset codes
or enable systems. The retail catalogue's existing Proxy_Disable category 3 is
retained; work/version policy remains the previously checked selected rule.

### Standalone mapping and remaining scope

[SecurityDisableTask](../../src/game/security_disable_task.cpp) uses the normal
installed-file/version admission, shared CPU dispatcher and selected
tasks.proxy-disable rule. C++ retains transient phase, endpoint, visibility,
presentation and cancellation state. Analysis/disable budgets and semantic
trace/partial outcomes remain Lua-owned. At a boundary, the task captures current
systems and uses the existing SessionSecurityChange for flags, selected trace
and authentication consistency. View preparation precedes guarded publication.
Task/session/access/security epoch, endpoint, current description and view identity
must still match after preflight. Go retains its original registry across a
preflight session reset; cleanup cannot resume or dereference a replacement owner. Work, flags and presentation publish once.
Errors retire the task without publishing the failed candidate; accepted earlier
disables survive. No default provider fallback exists.

The C++ window owns static controls, native extended bar conversion and caption
reveal, preflighting the complete target text and glyph rendering. Go restarts work without clearing presentation. Terminal time uses whole
seconds of the scoped monotonic task clock, extended across uint32 wrap with the
existing half-cycle bound. This preserves the strict interval comparison without
claiming the native Unix epoch phase. UTF-8 captions advance by whole graphemes.
Zero required work retains integer-indefinite conversion and bounds only the
rendered rectangle. Desktop owns software launch, view order, reopen and cleanup.
Seven English IDs give 1289 messages. Base 0.157.0/runtime v151, 33 behaviors/
68 exports, 35 runtime files, null schemas, Lua inputs and gameplay identity stay
unchanged. Body 19 stores accepted canonical effects, never a task or timer.

Go currently requires a canonical connected computer, without a login requirement.
Read-only initialized adapters and the local gateway reject before any work or
flag publication. This is an explicit unfinished domain, not native behavior.
MS8d3b2 must recover and persist initialized-target facts and integrate their
authentication/reset ownership before the parent tool slice can close. No social
offer generator is enabled by this intermediate checkpoint.

### Focused macOS checks

```sh
cmake --build --preset dev --target proxy-disable-task-contract software-launcher-contract hud-cpu-contract hacker-elite -j4
ctest --preset dev -R '^(proxy-disable-task-contract|software-launcher-contract|hud-cpu-contract)$' --output-on-failure -j2
```

All three selected checks pass. The final tool check passes in 18.31 seconds;
the current launcher check in 23.04 seconds, and the unchanged CPU check in
3.91 seconds. The application builds. Initial Desktop fixtures used activation
without hover and then selected a still-overlapping category row. The corrected
fixture uses pointer events, the native category and settled menu timing. These
were fixture errors, not production launcher fixes. The passive-pointer fix is
separate, grounded in the callback/setter evidence above, and its regression passes.

The owner checks default/custom work and partial outcomes, trace/no-trace,
same-endpoint reset during work, hidden work/timer/endpoint deferral, visible
retirement, strict terminal equality, Go restart, Close retention, zero-system
conversion, script/presentation/stale/caption rollback, preflight session retirement, stable banks/records/RNG,
fresh-process saved flags/reconnect tracing and no implicit writes. Real windows
check default Failed/Success and custom overrun width/captions, retained Go
presentation, passive pointer controls and Desktop installed-menu launch/Close.

A synthetic Desktop capture was inspected for control placement. Its colored
images and block glyphs are fixture data, not retail imagery/fonts. Native
execution, retail pixel/audio parity, physical input, complete startup/RNG,
initialized-target mutation and other-OS/hosted-CI results remain unverified.
