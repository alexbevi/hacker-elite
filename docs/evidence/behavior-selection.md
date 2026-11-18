# Resolved gameplay providers

M5b2 adds [ContentSet](../../src/content/content_set.h) and BehaviorInstance.
These are pack/runtime mechanisms, not recovered game policy. No base Lua,
mission command, UI callback, native timing or saved-state format is introduced.
The existing [candidate schema](gameplay-pack-candidates.md) and pinned Lua/
SHA-256 dependencies are unchanged. There is no new toolchain requirement.

## Discovery and resolution

ContentSet owns a CatalogSet, which reads the enabled directories once and checks
all identity, exact-version, dependency-order, cycle and catalog contracts.
Its retained ContentPack values also hold the original gameplay declarations and
source bytes. Two narrow friend declarations allow resolution without exposing
mutable pack internals or rereading directories. Catalog-only callers still use
CatalogSet without linking Lua. The separate `hacker-elite-content-runtime`
static target joins content and scripts for callers that need behavior dispatch.

Each qualified owned behavior initially provides itself. Explicit replacements
must name an existing target, include every mandatory export, declare no unknown
exports, and match argument kinds/order and result kinds. Optional target exports
may be omitted under [the current declaration contract](../content/runtime.md#implemented-m5b1-behavior-candidates).
Lua function names, code, limits and
provider-owned state schemas may differ. State persistence remains M9 work.
Competing replacements and chains are errors identifying the affected providers;
there is no directory-order winner or recursive replacement traversal.

Discovery/resolution executes no Lua, including unbounded initializers. A resolved
selection establishes declarations and provider identity; activation separately
checks that the selected module can initialize and supplies its declared functions.
Callers must finish activation before replacing a live execution owner. A failed
selection or activation returns no new owner and leaves retained owners usable.

## Gameplay selection fingerprint

Canonical JSON has kind `hacker-elite.gameplay-selection.v1` and contains:

- `runtime_contract`, the existing pinned Lua/patch/binding-surface tag.
- `packs`, sorted by gameplay pack ID. Each value contains its candidate SHA-256
  and a sorted array of direct dependencies that also contain gameplay.
- `providers`, every qualified behavior target mapped to its selected qualified
  provider, including unchanged/default and locally callable provider IDs.

The UTF-8/sorted-object/compact/no-final-newline encoding matches the local
candidate record. SHA-256 hashes that exact record. All enabled gameplay packs
participate, including owners whose behavior is replaced. Pure catalog packs,
translation contributions, catalog bytes/locales, display metadata, release
strings and catalog-only dependency edges are excluded. Exact release requirements
still validate before the record is built; changing a release requires updating
its dependents even when the gameplay fingerprint stays the same.

Input order and catalog dependency ordering are diagnostic, not gameplay identity
or script execution order. No initialization/event loop runs over that order.
Activation is explicit per owner. Future event delivery must use the session's
specified ordering, not derive it from translation-pack enumeration.
M9 must persist/compare the record before claiming save compatibility.

## Activation and calls

`ContentSet::activate(target, host, cancellation)` uses only retained source,
constructs an independent ScriptProgram and checks all declared Lua functions
with raw table lookups inside a protected C frame. The checks invoke no export
and cannot call a host operation. Initializers already reject host calls under
M5a. Extra Lua functions may exist but are not public operations.

BehaviorInstance owns a VM and copied export contracts; it survives selection
teardown and source removal. Calls map public operation names to the selected
Lua function and enforce exact argument/result kinds without numeric coercion.
Unknown operations and caller preflight errors preserve the VM. Script failures,
quotas, cancellation and wrong result kinds close it. Later calls report closure;
no error invokes the default provider. Diagnostics include target, provider,
source and operation where applicable. Prior host effects are not rolled back;
trusted operations still need domain validation and transactional mutation.

Instances are thread confined. Cancellation follows M5a's per-call shared atomic
flag or owner `cancel()` rules; destruction must wait for an active invocation.
There is no coroutine scheduler, live reload, cross-pack module import or automatic
host permission discovery. `script_api: 1` describes primitive invocation; domain
host functions still require an implemented, recovered use case.

## Checks

```sh
cmake --build --preset dev
ctest --preset dev -R '^behavior-|^gameplay-pack|^script-'
```

Python drives real default/custom dispatch, resolution failures, canonical hashes,
translation/release invariance, gameplay edges, source changes and activation/
invocation errors. The C++ lifecycle check activates after source removal,
retains instances after selection teardown, checks independent state, failed
activation preserving a live owner, initializer host-call rejection, cancellation,
preflight recovery and wrong-result closure. Existing candidate/VM checks cover
the lower boundaries. PROGRESS records executed presets and installed checks;
configured CI does not establish Linux/Windows/arm64 or minimum-toolchain coverage.
Native/default and custom help through the real UI remains M5c.
