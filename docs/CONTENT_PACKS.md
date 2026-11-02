# Content packs

Content packs hold recovered game rules, custom missions and localizable text.
This is the evolving design contract. No pack loader, Lua bindings or catalogs
exist yet. Update this document in the slice that implements or changes a
contract; distinguish implemented checks from planned capabilities.

[ARCHITECTURE.md](../ARCHITECTURE.md) owns engine boundaries and library choices.
[UPLINK-ARCHITECTURE.md](../UPLINK-ARCHITECTURE.md) owns native findings and their
implementation mappings. This file owns pack structure, selection, script APIs,
text ownership and compatibility. Keep native investigation logs in evidence
records rather than copying them here.

## Default and custom content

The default pack has the stable ID `org.hackerelite.base`. It contains recovered
native policy and text. Custom packs use the same registration, lookup and
validated host operations. The engine dispatches a behavior by ID through the
resolved content set. It must not bypass that lookup to call the default rule.

A custom pack can add missions, replace declared behaviors, supply translations,
or combine those contributions. It can use the mechanics exposed by the host
API. New mechanics may require C++ work. Replacing a rule does not replace
engine ownership, file parsing or state-integrity checks.

Default-pack parity checks select the reference locale/catalogs with custom
gameplay and translation overrides disabled. Custom-pack tests establish
extension contracts, not native parity. Preserve native evidence separately
from intentional custom changes.

## Structure and manifest

Start with local directories and a JSON `manifest.json`. A later ZIP packaging
slice must preserve the same logical paths and behavior. Online distribution,
subscriptions and hot reload are deferred. Planned repository layout:

```text
content/packs/base/
    manifest.json
    scripts/
    locales/
```

User packs live in a separate configured content directory. Do not modify the
installed default pack or retail archives. Create repository pack files only
when their first implementation lands.

The manifest must describe these fields. This is a logical contract; M4/M5 will
define and validate the versioned JSON schema and exact field names before
accepting user packs.

| Field | Contract |
| --- | --- |
| Manifest format | Supported format version; reject unsupported versions and unknown required features. |
| Identity | Stable pack ID, release version and title. Duplicate pack IDs are errors, including attempts to shadow the installed default pack's identity. |
| Script API | Required host API version and compatible Lua language version for packs containing code. These are separate from the pack's release version. |
| Dependencies | Required pack IDs and version constraints, including dependencies used for replacement targets or borrowed text. Define constraint syntax with the loader. |
| Contributions | Behavior/mission IDs, script entry points and declarative gameplay data they require. |
| Replacements | Explicit target ID to provider ID declarations. Dependencies alone do not authorize replacement. |
| Catalogs | Supported locales, default locale, catalog paths and namespaces the pack contributes to. |
| Persistent state | Schema versions for persistent behaviors/missions and supported migrations. Stateless contributions need no saved state. |
| Provenance | Authorship, license and origin of shipped scripts/text/data. Native evidence can link to repository evidence records. |

Use lowercase dotted pack IDs, such as `org.example.custom-help`. Qualify
behavior, mission and string IDs with their owning pack, for example
`org.hackerelite.base:login.help` and `org.hackerelite.base:login.help.body`.
Paths remain relative to the pack root with `/` separators. Reject paths that
escape the root and path/case collisions that cannot load consistently across
Linux, Windows and macOS. Restrict module lookup to declared pack content.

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
providers; the pack runtime is still pending.

M3d2's static login preview accepts a temporary developer file containing nine
legacy-byte display lines. That file is not a pack or catalog format. M4 must
replace it with qualified catalog lookup rather than keep a parallel fallback.
The retail panel/proceed images also contain English raster labels; translating
catalogs does not alter those images. Record them in the text inventory and
resolve asset localization through a separate declared replacement contract.

## Host API and mission lifecycle

C++ owns session state, validation, persistence, devices and resources. Scripts
receive stable IDs/checked handles, query supported state and request validated
operations. Keep globals and module caches isolated between packs; choose the
Lua-state arrangement in M5 when proving lifetime and resource limits. Do not
expose internal structs as a public writable API.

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

## Strings and translation packs

Scripts use qualified string IDs and typed named arguments. Catalogs belong to
the content that defines those IDs. Preserve translator context and validate
placeholder types. A replacement uses its provider's strings unless it
deliberately references a declared dependency's IDs.

Resolve the requested locale for that owner, then its declared default locale.
Missing keys after that are content errors with pack/key diagnostics. Do not
substitute unrelated default mission text for a missing custom string. M4
defines locale fallback details, formatting/plurals and catalog syntax.

A translation-only pack declares its target namespaces/dependencies and adds
locale entries without requiring a Lua VM. Replacing an existing locale/key
requires an explicit catalog replacement declaration. Resolve competing
providers as conflicts with the same explicit selection rule as behaviors.
Translation contributions do not replace rules or alter game identities.

## Saves and compatibility

Saves record resolved gameplay pack IDs, release versions for diagnostics,
gameplay fingerprints, provider selection, script API and persistent-state
schema versions. Compare that record before constructing the live session.
Missing packs, changed gameplay or unsupported state require a clear load error
or an explicit supported migration. Do not substitute default behavior when
opening a custom-pack save.

The gameplay fingerprint covers scripts, gameplay data, relevant manifest/API
contracts and resolved providers/dependencies. Catalog bytes, chosen locale,
display metadata and translation-only packs are tracked separately. Catalog-only
changes must not invalidate saves or alter gameplay RNG/event order. A release
version alone is not the gameplay compatibility test. M5 defines canonical
hashing rules; M9 implements the persisted compatibility check.

Execute a fixed gameplay snapshot for the session. Local file edits apply to
the next session; lazy module/data reads must match the recorded fingerprints.
Locale changes can update text independently under catalog lifetime rules.
Live script reload and removing a pack from an active mission remain outside
the initial contract.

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
retain the provenance requirements in [NOTICE](../NOTICE).

## Mapping recovered behavior into packs

For each Ghidra-backed slice, record the mapping in the Uplink architecture or
a linked `docs/evidence/` record:

| Record | Required detail |
| --- | --- |
| Native contract | Exact binary identity, qualified functions/addresses, trigger, branches, state reads/writes, timing, resource use and error paths. |
| Ownership | Policy in the default pack, mechanism/validation in C++, declarative data in the pack, display text in its catalogs. Explain temporary C++ policy. |
| Public identity | Pack ID, behavior/mission ID, script entry/module, host operations/events and persistent-state schema if applicable. |
| Text | Qualified string IDs, original use/encoding, named arguments and translator context. Keep resource paths and protocol constants separate. |
| Verification | Checks and revision, default-pack native comparison, extension checks, intentional differences and unresolved evidence. |

There need not be one Lua function per native function. Choose a complete
observable behavior with explicit inputs/outcomes. Preserve verified branch,
numeric, RNG and callback order in the default provider. Keep reference tests
able to identify that provider. Custom variants remain explicitly custom.

## Implementation checkpoints

| Stage | Work and acceptance |
| --- | --- |
| Before M4 | This contract selects default-pack ownership, IDs, replacement, text ownership and save separation. Runtime support remains unimplemented. |
| M4 | Implement manifest identity/catalog declarations as needed, qualified text lookup, translation contributions, fallback and placeholder checks. Record schema/catalog decisions and tested language limits here. |
| M5 | Freeze the first versioned manifest/API contract, implement behavior registration/resolution and bounded execution, and document fingerprints. Run default login help, replace it with a small custom Lua/string pack, and check conflicts, missing dependencies, cancellation and failures. |
| M8 onward | Extend flows and host operations from proven native contracts. Add mission APIs when their mechanics land. |
| M9 | Persist/validate gameplay identity and state; cover missing/changed packs, a supported migration and translation-only changes without gameplay invalidation. |
| M14 | Exercise installed base/custom packs, portability, notices and distribution validation. Record actual results; broad mission gameplay remains later work. |

Keep this contract current when each slice lands. Add a tested authoring example
once the API exists; until then, describe examples as designs. Add tests for
observable resolution, lifecycle and compatibility contracts, not documentation
wording or trivial manifest accessors.
