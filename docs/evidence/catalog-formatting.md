# Formatted catalogs and translation signatures

M4c2 connects the existing ICU formatter to catalog loading, selection and the
installed catalog probe. All fixtures use original text. No retail string,
native game rule, script entry or saved state changed; no Ghidra session was
needed. Native login/help extraction remains M4d and UI layout remains separate.

## Schema and ownership

[CONTENT_PACKS.md](../content/catalogs.md#implemented-m4c2-formatted-catalogs) defines
`messageformat-v1`, `icu-mf1`, the argument signature and authoring/probe examples.
The [M4c1 evidence](message-formatting.md) remains authoritative for the pinned
ICU API/build/data decision and supported syntax. No dependency or toolchain
minimum changed. Plain catalogs retain their literal-text contract.

ContentPack compiles every formatted entry with its declared locale and explicit
IcuData owner. Entry stores translator context, argument signature and compiled
Message; it discards the raw pattern after compilation. Compiled messages retain
the shared runtime, including across snapshot copies and failed replacements.
Loading borrows the optional data pointer; lookup/format performs no file read
or compilation. Plain-only callers still need no data initialization.

Owned nondefault entries and external contributions must match the original
owner default's format kind and complete name/type map. Even zero-argument plain
and formatted entries differ. CatalogSet validates contributions before provider
application, so replacing an owner default cannot redefine another translation's
argument contract. Existing dependency, explicit replacement and provider conflict
checks remain active for formatted entries.

Lookup and format share the exact/requested then owner-default resolver. Lookup
rejects formatted entries. Format checks exact names/types, handles plain only
with empty arguments and reports the same selected locale/fallback/provider.
ICU uses the entry's compiled locale. French zero and English zero deliberately
exercise different cardinal categories; requested French with missing key must
still render English `other`. No error retries another locale or provider.

The catalog reader and argument-file probe now share the internal strict JSON
parser. This preserves duplicate decoded keys, nesting, UTF-8 and safe parse-error
diagnostics in both callers. JSON types remain private. Argument tokens retain
integer versus floating type, with explicit unsigned-to-signed range validation
before constructing C++ values. Booleans/containers/null are rejected.

## Checks

[catalog_format.py](../../tests/catalog_format.py) and its original
[fixture builder](../../tests/catalog_format_fixture.py) check selected/provider
reporting, exact/default locale rules, contributed default replacement, conflicts,
named reordering/literal Unicode values, plain/empty entries, locale numbers,
owned/contributed signature changes, feature/schema gates, explicit data ownership,
eager malformed/unselected pattern rejection and unknown formatted-entry languages.
Argument checks cover integer/number/string distinctions, missing/extra/wrong names,
range failures, duplicate keys and invalid UTF-8/surrogate input.

[The C++ lifecycle helper](../../tests/catalog_format_lifecycle.cpp) checks direct
candidate guards, raw-pattern lookup rejection, plain-argument rejection, failure
rollback and formatted snapshots after file removal, original runtime-owner
destruction and snapshot copy/destruction. The installed probe repeats all seven
public groups from another working directory; its omitted lifecycle helper is
an explicit skip. Existing plain/parser/path/selection and formatter tests remain
part of CTest.

[historical slice log](../STATUS.md#historical-checks) records actual builds, sanitizers, installation,
documentation examples and source integrity. Configured CI is not proof of OS
execution. These checks establish formatted content resolution and ownership;
they do not establish native strings, gameplay, Lua replacement, save compatibility,
Unicode editing/reveal/shaping/bidi/font coverage or UI parity.
