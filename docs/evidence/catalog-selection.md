# Explicit catalog selections and translations

M4b extends the M4a manifest with `translations-v1` and adds CatalogSet. It is a
new content mechanism, with original synthetic strings in its checks. No native
game rule, string, script entry or saved state was recovered or changed. The GUI
still uses the static preview's developer text file. Native login/help extraction
and its qualified base-pack mappings remain M4d; Lua behavior selection is M5.

The implemented authoring contract and complete translation example live in
[CONTENT_PACKS.md](../content/catalogs.md#implemented-m4b-translation-selection).
No new library or toolchain floor is needed. Existing JSON/path/UTF-8 validation
also handles contributed catalog files; the new capability is explicit so an
older reader cannot silently ignore it.

## Ownership and resolution

[ContentPack](../../src/content/content_pack.h) parses a candidate, including
exact dependency versions and contributed messages. Its direct single-owner
lookup remains available for M4a data, but rejects unresolved dependencies or
contributions. JSON types remain private. A translation-only candidate has no
owned namespace or default locale.

[CatalogSet](../../src/content/catalog_set.h) owns the explicitly enabled pack
values, dependency order and provider index. It is the narrow friend that can
resolve candidate data; it does not expose mutable catalogs. Resolution proceeds
in these stages:

1. Parse all selected candidates and reject duplicate IDs/input-limit violations.
2. Verify direct dependencies and exact versions. Topologically order by the
   smallest ready ID; report IDs left blocked by a cycle.
3. Check contributions against original owner catalogs. Validate namespace
   permission, default-key membership, exact-locale replacement declarations and
   competing suppliers before modifying any owner messages.
4. Apply the validated messages to the staged owner catalogs and retain the
   supplying pack IDs. Discard redundant parsed contribution payloads.

The existing owned-locale lookup implements fallback for both single-pack and
resolved use. The provider index uses the locale that lookup actually selected;
a translated owner default therefore remains correctly attributed on fallback.
Results own their text/context/locale/provider strings. No lazy file I/O or
script call occurs during lookup. Replacing a complete snapshot requires a
successful load; edits or failed resolution cannot mutate an older value.

This resolver is independent of retail Resources priority. It does not infer a
default pack, discover enabled directories or choose one conflicting translator
by filesystem order. It handles text, not the future behavior provider registry,
script dependency graph or gameplay fingerprint. M5 may reuse the proven manifest
and dependency contracts while adding those actual script callers.

## Checks and limits

[catalog_selection.py](../../tests/catalog_selection.py) generates owned and
translation-only packs. Tests cover explicit replacements/new entries, empty
text, namespace isolation, mixed owned/contributed text, owner-default fallback,
exact dependencies, missing/changed/self/cyclic dependencies, duplicate IDs,
direct permission, stale/unknown targets, conflicting providers for all input
orders, disjoint providers, schema/feature gates, contributed path/locale checks
and eager rejection of unused corrupt content.

[The C++ lifecycle check](../../tests/catalog_selection_lifecycle.cpp) mutates
its synthetic contribution, rejects a replacement and removes fixture manifests.
It checks that active/copy results still work and that direct candidate lookup
cannot bypass resolution. The installed probe repeats the public selection tests
outside the checkout; its omitted lifecycle helper is an explicit skip.

M4a's parser/path tests remain relevant and run unchanged. Filesystem-conditional
case/symlink skips and local/CI platform distinctions are recorded in
[historical slice log](../STATUS.md#historical-checks). These checks establish text resolution, not
formatted plurals, Unicode UI layout, script replacement, save compatibility or
original-game parity. M4 remains in progress.
