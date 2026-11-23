# Lua game rules and C++ presentation

## Accepted ownership

Lua owns game rules; C++ owns UI/UX flow and functional mechanisms. The earlier
UX Lua providers have been retired. [The runtime inventory](runtime-inventory.md)
lists active owners/hosts; [STATUS](STATUS.md) records remaining acceptance.

Lua owns initialization, game-world data, simulation conditions, gameplay timing
and outcomes. C++ owns the frame loop, deterministic dispatch, validated state
operations, storage/integrity, input, widgets, screen/pane navigation, focus,
presentation timing, animation and UI sound/music. A rule can choose narrative
content and emit a semantic outcome such as delivered mail. It cannot choose a
screen, animate a field or play a notification sound. C++ presents the resulting
state through localizable catalogs.

Player actions may change persistent state through C++ operations. That alone
does not make their button dispatch, draft capture or route-list manipulation a
Lua rule. Semantic permissions and game consequences belong in rules; index,
range, reference, lifetime and supported-operation checks remain in C++.

For each new or revised export, document the gameplay trigger, facts visible to
Lua, permitted effects, invocation frequency and failure behavior. Exercise one
meaningful Lua-only variation through the normal game path. For a purchase,
check that the displayed price, debit and restored inventory agree under a
replacement rule. See the [market contract](content/software.md#software-market-contract).

## Extension and persistence contracts

- Activate every game rule through ContentSet::activate. Defaults and explicit
  custom replacements use the same resolver, signatures and resource budgets.
  Provider failure never selects an implicit fallback rule.
- Game hosts expose semantic observations and validated candidate operations,
  not widgets, navigation commands or writable world pointers. C++ preflights
  compound effects and publishes them once. Preserve native numeric/RNG/order
  semantics in the default rule; define custom differences explicitly.
- Use the session clock and RNG for gameplay. UI ticks, reveal, animation,
  autosave, focus, navigation and audio cues stay in C++. A custom UI flow or a
  changed clock increment does not establish moddable gameplay.
- Keep one active implementation. Removing/changing a Lua API also updates the
  manifest/features, runtime contract, consumers, installation and meaningful
  default/custom checks. Preserve C++ timing, cancellation, text and lifetime
  contracts; do not build a second UI scripting language.
- Canonical world state persists through the session record. Campaign behaviors
  can share [bounded state owned by their pack](content/sessions.md#pack-owned-campaign-state).
  Current providers have null VM state schemas. Lua locals, closures, handles
  and heaps are transient. Non-null required provider schemas reject as UnsupportedState.
  Add bounded schema-aware export/import if a new rule actually needs durable
  provider state; do not disguise it as transient state to bypass persistence.
- Saves retain gameplay identity for diagnostics and bind live rules from the
  active selection. Preserve known world facts across provider/catalog changes.
  Schema, version, checksum and reference integrity still validate. See
  [saves and compatibility](content/sessions.md#saves-and-compatibility).
- C++ owns UI string lookup. Game-produced narrative references retain their
  producer's authority and named arguments. Catalog-only changes remain
  independent of gameplay identity. Keep protocol identities separate from
  translated captions.

## Required gameplay acceptance

The required end-to-end condition is:

> A custom Lua pack changes a recurring gameplay rule, its consequences survive
> save/reload deterministically, and the existing C++ UI displays those
> consequences without modification.

For a new recurring rule:

1. Recover trigger, schedule, inputs, mutations, numeric/RNG semantics, ordering
   and failures in Ghidra before designing its host API.
2. Implement validated C++ dispatch/publication and persisted scheduling/state.
   Restore must neither repeat a completed effect nor lose the next one.
3. Check default native behavior and custom replacement separately through the
   same public selection/activation API. Demonstrate a distinct retained game
   consequence in the existing UI.
4. Compare uninterrupted execution with session/process restarts over multiple
   due boundaries using controlled clock/seed. Match world, RNG, schedule and
   event order; check failed publication, stale/unsupported state, provider
   errors without fallback and catalog-only changes.

Native-backed loan interest completes this bounded acceptance locally:
[recovery](evidence/loan-interest.md) and
[recurring restart/UI proof](evidence/recurring-interest.md). The default and
capped custom rule publish loan, notices and saved deadline together under the
shared world gate. Gateway rent and full mission/world simulation are outside
that proof. Physical input, audible output and native full-flow parity remain
separate checks in [STATUS](STATUS.md#open-acceptance-and-reported-defects).
