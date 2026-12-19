# Lua execution and replacement

[All content contracts](../CONTENT_PACKS.md). Read only the affected domain.

## Script debug logging

Runtime org.hackerelite.lua-5.5.1.v124 adds the common host function
`host.debug(component, level, message) -> nil`. Packs using it declare
`debug-log-v1` alongside `behaviors-v1`. Base 0.125.0 declares this capability;
exact test/replacement dependencies advance with it. There is no new behavior,
export or saved field.

Component is a name from [the central registry](../../src/debug/components.def).
The tracing component is accepted from runtime org.hackerelite.lua-5.5.1.v170
through the existing debug-log-v1 binding; no new feature or host is required.
Level must be an integer 1..5 without coercion, and message must contain 1..1024
bytes. Validation applies even when output is disabled. Messages share the C++
verbosity/component filter and stderr stream, with host-owned behavior, provider,
script and export fields. Control bytes are escaped. The host does not parse a
Lua message as a format string and does not expose file/console libraries.

The debug name is reserved. Each VM retains capacity for 64 caller bindings plus
this common binding. Calls are allowed only during exported invocations, consume
the usual host-call/instruction budgets and preserve cancellation checks. A bad
call fails the selected provider through the existing host-error path, without
default fallback. Diagnostic formatting/output uses bounded stack storage and
cannot unwind a valid operation. Default and custom providers use the same API.

Logging options are not saved, hashed or passed into rules. Adding this host
surface advances the runtime contract and therefore gameplay identity; adding
calls to a rule changes its normal source identity. Saved gameplay fingerprints
remain diagnostic under the existing save contract. No state schema changes.
See [logging policy](../DEBUG_LOGGING.md) for the level/component inventory and
the ban on entered text, credentials, payloads and repeated per-tick output.

Base tutorial diagnostics report candidate lesson/suspend outcomes through
`host.debug("tutorial", 2, ...)`. The C++ progression owner logs accepted publication
separately. Diagnostic messages contain semantic IDs, not localized narrative.
They do not change lesson IDs, exports or persistent state.

Base file-mission diagnostics use the `mission` component for bounded candidate
reasons. C++ adds the mission ID to validated evaluation records and reports
completion IDs, remaining missions and scores only after world publication.
Offers prepared during initialization are labeled candidates. Registration does
not add mission acceptance, generation or campaign progression.

## Selection and replacement

Resolve one explicit enabled-pack selection before starting a session:

1. Read manifests without executing scripts. Validate identities, versions,
   contained paths and dependencies. Reject missing or cyclic dependencies with
   the affected pack IDs.
2. Build the contribution registry in dependency order with a documented stable
   tie-break. Reject duplicate contribution IDs. Build replacement mappings only
   for declared targets whose public contract the provider satisfies.
3. Reject multiple replacements for the same target. The player must disable a
   contender or select one explicitly. Filesystem enumeration and Lua execution
   order must not choose a winner. Initially allow one direct replacement per
   target; replacement chains and global monkey-patching are unsupported.
4. Validate scripts/catalogs and stage registration before activation. Discovery
   and registration must not mutate a live game. If activation fails, report
   the pack, contribution and cause without partially changing active content.
5. Freeze the resolved gameplay selection for the session. All calls use the
   selected provider. Provider errors must not silently call the default rule.
   Changes apply to a new session or an explicit supported load/migration, not
   midway through a running mission.

An added mission can register `org.example.training:first-job`. A different
provider could explicitly replace `org.hackerelite.base:login.help`. These are
distinct actions: publishing a similarly named Lua file does not override an
ID. Record exact registration syntax and callback signatures when M5 implements
them.

Keep this resolver separate from `Resources` and native archive precedence.
Packs request retail resources through host APIs. They do not gain arbitrary
filesystem access or override every retail member by appearing later in a
search path. Future asset replacement needs its own declared contract.
M2 implements retail dataset mounts and loose-file overrides through the C++
`Resources` owner. That API does not discover packs or select behavior/catalog
providers. CatalogSet resolves text separately; script behavior resolution
remains M5 work.

M12a1a adds the C++ retail gateway definition catalog for inspection metadata.
`data/gatewaydefs.txt` follows Resources precedence, independently of selected
packs. Padded legacy definition names remain resource identities, not catalog
text. The probe exposes no script host or replacement provider. Base 0.47.0,
runtime org.hackerelite.lua-5.5.1.v47 and resolved gameplay identity stay fixed.
The hardware pane must introduce its own selected behavior/text mapping in a
later slice; this parser does not install a C++ game rule.

The live login resolves the selected catalog directly. Static application
previews and their temporary developer text input are retired.

## Host API and mission lifecycle

C++ owns session state, validation, persistence, devices and resources. Scripts
receive stable IDs/checked handles, query supported state and request validated
operations. Keep globals and module caches isolated between packs. M5a now uses
an independent VM per execution owner. Do not expose internal structs as a public
writable API.

Mission authors will need eligibility/offering, acceptance, ordered progress
events, completion, failure/cancellation and rewards. Add each event/operation
when its underlying mechanic exists. Document payloads, delivery order,
re-entrancy, numeric semantics and state changes. Obtain time and RNG from the
session host. Keep queries free of side effects and stage compound mutations
so a failed callback cannot leave a half-awarded reward.

Give each mission instance its own namespaced serializable state. Cancellation
or owner teardown removes pending work and callbacks. Save stable state and
scheduled-event descriptions where needed; reconstruct execution on load.
Do not serialize closures, VM stacks, object pointers or arbitrary Lua objects.
Record API/state migrations before changing persisted contracts.

An API addition needs an actual recovered or authoring use case and focused
checks. Do not build a speculative mission framework during the help-flow slice.

## Implemented M5a execution boundary

[ScriptProgram](../../src/scripts/program.h) owns one isolated VM per execution owner;
pack/session orchestration remains M5b. Source modules return a table of named
exports; host calls are unavailable during initialization. Synchronous export
calls accept up to 16 primitive values and return one primitive. Bindings declare
exact kinds/arity and expose no Lua state or C++ object pointers. Strings preserve
bytes; future host operations must validate text/IDs and catalog ownership.

[Runtime evidence](../evidence/lua-runtime.md) defines limits, supported libraries,
source-only loading and C/C++ error separation. A failure or cancellation closes
the context, and reentry rejects. There is no default-provider fallback, rollback
of prior host effects, coroutine serialization or live reload. Stage compound
mutations in the relevant host operation. Time/RNG are absent from the script
surface; gameplay ordering must not depend on unspecified `pairs` order.

Lua 5.5.1 plus the two pinned upstream numeric fixes is part of the future
execution/fingerprint contract, not a user-selected system library. The probe
is a mechanism harness, not a behavior provider. No manifest/script API version,
base-pack script or new pack capability is declared in M5a. M5b must add explicit
behavior registration/resolution, immutable source snapshots, compatible host API
versions and gameplay fingerprints. M5c then maps the recovered help trigger,
strings, timing, results and owner cancellation through the selected provider.
Default/custom flows must use the same dispatch path; completing the VM does not
complete M5 or establish native gameplay parity.

## Implemented M5b1 behavior candidates

ContentPack now owns catalog and gameplay candidate data; it replaces the former
CatalogPack class name. Manifest `format_version` stays 1. `behaviors-v1` enables
and requires `script_api`, `lua`, `behaviors`, `replacements` and `dependencies`.
`catalogs-v1` remains required. There may be up to 32 unique supported required
features; unknown features/fields still fail. Dependencies no longer require
`translations-v1` when `behaviors-v1` is present; translation contributions still
do. Script-only packs use empty catalogs and null default locale.

A behavior-enabled manifest adds these fields to the common identity/provenance
and catalog fields:

```json
{
  "requires": ["catalogs-v1", "behaviors-v1"],
  "script_api": 1,
  "lua": "5.5",
  "dependencies": {},
  "behaviors": {
    "demo.echo": {
      "script": "scripts/echo.lua",
      "exports": {
        "start": {"function":"enter", "arguments":["string"], "result":"string"}
      },
      "state_schema": null
    }
  },
  "replacements": {}
}
```

`script_api` is exactly unsigned integer 1, independently of the pack release.
Lua language is exactly `5.5`; the engine pins its release/patch execution
contract separately. This describes the primitive invocation mechanism, not a
new game-command API. Game host operations still need their recovered use case.
There are 1..256 local behavior IDs using the existing local-ID spelling, and
1..32 public exports per behavior. Public/Lua function names are 1..64-byte ASCII
identifiers (letter/underscore, then letters/digits/underscores). Each export
requires `function`, `arguments` and `result`; at most 16 argument kinds, chosen
from `nil`, `boolean`, `integer`, `number`, `string`. Result is one of those kinds.
The declaration does not prove the source actually exports/returns that contract;
activation and invocation enforce it.

With `optional-exports-v1`, an export may include the boolean `optional` (default
false). A target marked optional permits replacements to omit that operation.
A declared optional operation still requires its Lua function at activation;
calling an omitted operation fails without falling back. Omitted and false
markers normalize identically; true is part of the gameplay digest.

`state_schema` is required: null for stateless declarations, otherwise a positive
32-bit schema version. This is identity metadata; saved-state transport,
validation and migration remain M9. Optional `limits` requires all three keys:
`heap_bytes`, `instructions`, `host_calls`, using M5a's supported ranges/defaults.
Normalization records defaults explicitly in the digest. Host APIs must still
bound C/host work; these limits do not promise a wall-clock deadline.

Source paths use existing portable root/role rules. Shared modules are read once;
each must be nonempty UTF-8 text without NUL/binary prefix, at most 1 MiB. The
64 MiB pack and 256 MiB catalog-selection input totals include source bytes.
ContentPack retains those exact bytes and hashes. It does not compile/execute
Lua or select a live provider. No lazy filesystem reads or module search paths.

`replacements` maps qualified targets to owned local behavior IDs. For example,
`"org.example.original:demo.echo": "custom.echo"` requires a direct dependency on
`org.example.original` and a local `custom.echo` declaration. There are at most
256 mappings. Target existence, public-contract compatibility, competition
and replacement-chain policy remain M5b2. Discovery alone does not authorize a
replacement or mutate the current session.

[Candidate evidence](../evidence/gameplay-pack-candidates.md) defines the canonical
per-pack record and SHA-256 encoding. Catalogs, locales, release/display metadata,
root paths and dependency release strings do not affect that local digest.
Code, behavior contracts, state schemas, resource limits and replacements do.
Pure catalog packs have no gameplay record. The resolver must add actual
providers/gameplay dependency relationships to form a session identity; the
per-pack digest is not that identity or an implemented save-compatibility check.

## Implemented M5b2 selection and activation

[ContentSet](../../src/content/content_set.h) loads one explicit enabled selection,
reusing CatalogSet's identity/exact-version/dependency/cycle/catalog checks.
Every owned behavior initially provides itself. A replacement must target an
existing behavior, declare every mandatory target export and no unknown exports,
and match ordered argument/result kinds for each declared export. Optional target
exports may be omitted. Its Lua names, code, limits and provider-owned state schema
may differ. Competing providers and replacement chains reject. Input order never
selects a winner. Direct dependencies and exact versions remain required.

Discovery and resolution execute no Lua. On first use, `ContentSet::activate`
compiles the selected provider's retained source into an immutable in-memory
chunk with Lua debug metadata. Activations of the same qualified provider share
that chunk, including through copies of the selection. Failed or cancelled
compilation leaves the slot empty for a later retry. Each activation loads and
evaluates the chunk in a fresh VM and checks the declared Lua functions by
protected raw lookup before returning a BehaviorInstance. Activation validates
function presence without invoking exports to infer signatures. The instance
accepts only declared public exports, enforces their declared kinds and maps them
to the selected Lua names. Default and custom providers follow the same path.

The provider's declared heap limit independently caps the compiler VM's live
Lua heap, the generated chunk's byte count, and the execution VM's live Lua heap
including chunk loading. Packs still supply Lua source, and compiled chunks
stay in memory for the lifetime of the selection cache. Direct ScriptProgram
creation continues to load source.

A failed activation returns no instance. Construct the replacement before changing
a live owner. Instances outlive source files and the selection, own independent
VM state and follow M5a's thread/cancellation rules. Caller preflight errors preserve
the context; script failures, quotas, cancellation and wrong result kinds close it.
No failure calls a default rule. Host effects still need domain transactions.
No new game host operation or base script is supplied by this mechanism.

The canonical gameplay selection record contains the runtime-contract tag,
all enabled gameplay pack IDs/local digests and direct gameplay dependency edges,
and every target-to-provider mapping. Sorted compact UTF-8 JSON without a trailing
newline is hashed with SHA-256. Pure catalog nodes/edges, translations, locales,
display metadata and release strings are excluded; release requirements still
validate. The record is unchanged by enabled-pack input order. The
[save contract](sessions.md#saves-and-compatibility) defines fingerprint handling
and compatibility on restore.

The installed pack probe adds:

```sh
hacker-elite-pack-probe --selection /path/to/base /path/to/custom
hacker-elite-pack-probe --invoke org.example.flow:sample.flow start arguments.json /path/to/base /path/to/custom
```

Append `--icu ICU_DATA_FILE` for formatted catalogs. Selection mode reports the
canonical record/hash, provider map and diagnostic pack order. Invoke mode reports
the selected provider, typed result and selection hash. `arguments.json` uses
M5a's array of `{"kind":"integer","value":41}` records; no host functions are bound
by the probe. [Evidence](../evidence/behavior-selection.md) records exact hashing,
activation/failure behavior and checks. Lua syntax/export validation happens at
activation, not discovery; a resolved candidate is not a live or tested provider.

## Downloaded code and failure handling

Load Lua source only. Expose allowlisted host operations and pack-local module
loading; omit unrestricted I/O, OS, debug and native-module access. Apply
execution and memory budgets to callbacks and any supported coroutines. Bound
host operations too: an instruction hook cannot interrupt arbitrary native
work. Protected calls catch script errors but do not impose resource limits.
Lua documents allocator control through
[`lua_newstate`](https://www.lua.org/manual/5.4/manual.html#pdf-lua_newstate)
and instruction-count hooks through
[`lua_sethook`](https://www.lua.org/manual/5.4/manual.html#pdf-lua_sethook).
These are implementation tools, not a claim that a sandbox already exists.

Report pack ID, behavior ID and script location on failure. Preserve a defined
session state, cancel affected pending work and present an explicit recovery
or stop outcome. Do not hide errors by switching providers or granting broader
access. Test limits and failure policy before advertising downloaded-code
support. Packages carry authorship/license notices and exclude retail inputs;
retain the provenance requirements in [NOTICE](../../NOTICE).
