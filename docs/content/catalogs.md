# Catalogs and text

[All content contracts](../CONTENT_PACKS.md). Read only the affected domain.

## Implemented M4b translation selection

Enable packs by passing an explicit list of directories to CatalogSet or the
probe. The engine does not scan folders or automatically enable dependencies.
The single-directory probe syntax also resolves a selection, so it reports
missing dependencies instead of ignoring declarations. The additional mode
reports the supplying pack and resolved order:

```sh
hacker-elite-catalog-probe --selection fr org.example.training:training.greeting /path/to/training /path/to/training-fr
```

The translation pack's `manifest.json` can be:

```json
{
  "format_version": 1,
  "requires": ["catalogs-v1", "translations-v1"],
  "id": "org.example.training-fr",
  "version": "1.0.0",
  "title": "French training translation",
  "default_locale": null,
  "catalogs": {},
  "dependencies": {"org.example.training": "1.0.0"},
  "translations": [
    {
      "namespace": "org.example.training",
      "locale": "fr",
      "path": "locales/training.fr.json",
      "replaces": ["training.greeting"]
    }
  ],
  "provenance": {
    "author": "Example translator",
    "license": "CC0-1.0",
    "source": "Original example translation"
  }
}
```

The declared `locales/training.fr.json` uses the same catalog schema:

```json
{
  "format_version": 1,
  "locale": "fr",
  "messages": {
    "training.greeting": "Salut à bord !"
  }
}
```

The two supported `requires` values may appear in either order, once each.
`catalogs-v1` is always required. `translations-v1` permits and requires the
`dependencies` object and `translations` array. Without that feature, those
fields fail. Unknown fields/features still fail; an older M4a reader rejects
the new required feature. No incompatible format-version change is needed.

Dependencies map pack IDs to exact supported release strings, such as `1.0.0`.
There are no ranges or automatic upgrades. Self dependencies, missing packs,
wrong versions, duplicate pack IDs and cycles fail before publication. A pack
may declare dependencies without contributing translations; it still needs
`translations-v1` and an empty `translations` array. It can retain its own
catalogs at the same time. Duplicate identity is an error even for two copies
of `org.hackerelite.base`; paths and input order do not select a winner.

An owned namespace keeps the M4a default-locale/catalog rules. A translation-only
pack uses `default_locale: null`, empty `catalogs`, and at least one contribution.
It has no owned string namespace or fallback text. A pack combining owned text
with contributions retains a declared default locale and nonempty owned catalogs.
The target namespace must be a direct dependency with owned catalogs. A transitive
dependency does not grant translation access, and own text belongs in `catalogs`.

Each contribution requires exactly `namespace`, `locale`, `path` and `replaces`.
It must be nonempty and may only supply IDs defined in the target's default
catalog. New locales and previously untranslated keys may be added with an empty
`replaces` list. Every entry already present in the owner's exact locale/key
must be named in `replaces`. Replacing owner-default text also needs that explicit
declaration. A replacement key must be unique and supplied by this contribution;
stale targets and duplicate namespace/locale declarations fail. Paths share the
M4a spelling/containment checks and must be distinct across the pack's own and
contributed catalogs.

Two enabled contributors supplying the same namespace/locale/key conflict, even
if one depends on the other or both declare replacement. Replacement chains are
unsupported. Disable a contender to resolve the selection. Different keys in
the same namespace/locale can have different suppliers. Validation compares all
contributions with original owner catalogs before applying any of them, so a
previous contribution cannot authorize a later replacement.

Dependencies determine order, with the lexically smallest ready pack ID breaking
ties. Input-directory order never chooses a text provider. Lookup uses the
resolved exact locale/key, then the owner's resolved default locale/key. It
never uses a translator's default locale. Provider identity follows the actual
selected entry, including fallback. `--selection` adds `provider` and `packs`
to the probe JSON; `pack`/`version` continue to identify the namespace owner.

A selection accepts 1..128 explicitly enabled packs, at most 128 dependencies
and 256 contributions per pack, and 256 MiB of combined manifest/catalog input.
Per-file/per-pack M4a limits still apply. These are input limits, not a total
allocation budget. Parsing/resolution stages a new owned snapshot. Failure
preserves the caller's existing selection; lookup reads no files. An unresolved
ContentPack candidate with dependencies/contributions rejects direct lookup.

This is catalog selection only. There is no Lua VM, behavior registry, live
reload, gameplay fingerprint or save-compatibility implementation. Exact catalog
dependencies do not define the future saved-game compatibility policy. M5/M9
must keep translation-only selection separate from gameplay identity.
[Selection evidence](../evidence/catalog-selection.md) records checks and limits.

## M4c1 formatter boundary

The independent [Message API](../../src/i18n/message.h) and developer probe now
implement stable ICU MessageFormat 1. M4c2 connects it to catalogs below through
an explicit capability and formatted-message schema. Plain entries keep literal
braces and accept no arguments. An older reader rejects the new capability
rather than displaying raw syntax.

The formatter uses a named signature with `String`, `Integer` and `Number`
arguments, supplied as UTF-8 strings, signed integers and finite doubles. Names
start with an ASCII lowercase letter and continue with ASCII letters/digits or
underscore, at most 64 bytes. Each declared name must occur in the pattern; each
call must supply exactly the declared names/types. Integers/doubles are distinct,
with no coercion. Numeric magnitudes are limited to 9,007,199,254,740,991 because
ICU plural comparisons use doubles. String values are literal and never parsed
as nested patterns.

Supported syntax includes `{user}`, `{amount,number}`, number styles `integer`
and `percent`, `select`, `plural` and `selectordinal`. ICU supplies quoting,
`other` validation, explicit `=n` selectors, plural offsets and `#` substitution.
M9a1 also accepts exactly `::precision-integer group-off` and
`::precision-integer group-off integer-width/*00` as number styles, for ungrouped
calendar fields and minimum two-digit clock padding. Other number skeletons,
date/time, currency, choice and custom formats are unsupported.
All branches validate eagerly, including arguments absent from the selected
branch. Pattern/string inputs are strict UTF-8 without NUL, at most 65,536 bytes.
Limits are 64 arguments, 256 references, 16 nested branches and 1 MiB output.
The output limit applies after ICU formatting, not to peak allocation.

A caller supplies an explicit lowercase ICU language tag; unknown languages
fail. The formatter never chooses the host's default locale. This stand-alone
probe does not implement catalog fallback. M4c2 compiles each entry with its
declared locale and selects it before formatting. An English fallback uses
English plural/number rules, even when French was requested. An external
translation must match the owner's default format/argument signature before
publication; its pattern and branch choices remain translator-owned.

Raw compatibility fields that need stable text can resolve a plain entry from
the catalog owner's default locale before translation overlays. The lookup
enforces the selected behavior's catalog authority. Membership receipts use
this path for NPC account logs. Their mail still resolves through the display
locale and its selected overlays.

ICU data is a trusted engine installation resource, separate from catalog paths.
Packs cannot replace it or initialize their own ICU runtime. Compiled messages
retain their data owner and copies share immutable pattern/signature storage;
format calls serialize access to ICU's internal caches. Detailed sources and
checks are in [formatting evidence](../evidence/message-formatting.md). Unicode
rendering, shaping/bidi, editing/reveal and the GUI remain later slices.

## Implemented M4c2 formatted catalogs

A pack declaring any formatted owned or contributed entry adds `messageformat-v1`
to `requires`. Translation contributors still need `translations-v1` and the
existing exact dependency/replacement declarations. Supported capabilities may
appear in any order, once each; `catalogs-v1` remains required. For an owner:

```json
["catalogs-v1", "messageformat-v1"]
```

An `icu-mf1` message requires exactly `format`, `text` and `arguments`.
The last field maps named arguments to `string`, `integer` or `number`. It is
required even when empty. All other fields, UTF-8/path/input limits and qualified
IDs keep their existing meaning. For example, `training.queue` in the English
catalog may contain this entry:

```json
{
  "format": "icu-mf1",
  "text": "{user}: {count,plural,one {# request} other {# requests}}",
  "arguments": {"user": "string", "count": "integer"}
}
```

The French entry may reorder the arguments and choose its own plural branches:

```json
{
  "format": "icu-mf1",
  "text": "{count,plural,one {# requête pour {user}} other {# requêtes pour {user}}}",
  "arguments": {"count": "integer", "user": "string"}
}
```

Every owned translation and contributed entry must match the original owner's
**format kind and entire named argument/type signature**. Declaration order does
not matter. A translator cannot add/drop/rename an argument, change integer to
number, or replace plain with formatted text, even with zero arguments. Existing
replacement/provider conflict rules still apply. The original owner default
remains the contract even if another provider replaces its default-locale text.
Pattern wording may differ. Malformed patterns, unsupported formats,
unknown formatted-entry languages and incompatible signatures fail the whole
load before publication, including content that was not queried.

`ContentPack::load` and `CatalogSet::load` accept an optional `const IcuData *`.
Any formatted entry requires it during loading. Compiled values retain the shared
runtime; the caller need not keep its original owner alive afterward. Plain-only
loads continue without data initialization. No catalog field controls the engine
data file or host locale. Patterns compile with their declared catalog locale;
exact/requested then owner-default selection runs before formatting. There is
still no implicit parent-locale lookup, and no retry after a formatter error.
Results own text and retain selected locale/fallback/provider reporting.

`lookup(locale, id)` accepts plain entries and rejects formatted ones, preventing
raw patterns from reaching a screen. `format(locale, id, arguments)` requires the
exact typed signature. It also handles plain entries with an empty argument map,
without interpreting braces/apostrophes/percent signs. Empty formatted text with
an empty signature is valid. Wrong/missing/extra arguments are content errors
with owner/key/selected-locale diagnostics.

The installed probe adds this mode:

```sh
hacker-elite-catalog-probe --format /path/to/icudt79l.dat /path/to/arguments.json fr org.example.training:training.queue /path/to/training
```

An original `arguments.json` for the example:

```json
{"user": "Zoë", "count": 0}
```

The selected French text is `0 requête pour Zoë`. If the French key is absent,
the English fallback is `Zoë: 0 requests`, using English's plural rules. Output
is the existing selection JSON, including owner, provider, locale, fallback and
dependency order. The argument file is an explicit developer input, at most 1 MiB
and 64 names, parsed with the same strict UTF-8/duplicate-key/depth rules as
catalogs. String values map to string arguments; integral JSON tokens in signed
64-bit range map to integers, and decimal/exponent tokens map to numbers.
`0` and `0.0` therefore have different types. Booleans, null, arrays and objects
are unsupported; the formatter's finite/exact-range/text limits still apply.

[Catalog-format evidence](../evidence/catalog-formatting.md) records API/lifecycle
checks. No retail strings, Lua providers, saved gameplay identity or GUI layout
were added. M4c3 supplies Unicode editing/reveal/layout; M4d integrates native
base strings with the preview.

## M4c3a Unicode text boundaries

Catalog/formatter output remains UTF-8. The C++ TextBuffer now supplies extended
grapheme boundaries, editing and reveal for that output. This adds no catalog
field, required capability, Lua binding or pack-selected Unicode data. Default
and custom content will use this same mechanism when the UI integration lands.

A buffer owns its text and logical caret, retains the pinned IcuData runtime and
preserves bytes without normalization. All caret/edit/reveal positions are
**grapheme indices**, not byte/code-point counts or visual bidi positions.
Replace uses a half-open grapheme range, validates/segments a complete candidate
and commits only on success. Joining combining marks, emoji or regional indicators
can change boundaries outside the replaced range. The new caret goes to the first
boundary at or after the inserted bytes, including after a joined cluster when
its former boundary disappears. Backspace/delete each remove a whole adjacent
cluster. Previous/next movement saturates at the ends. Reveal returns an owned
prefix, clamps excess counts and does not move the caret.

Inputs are strict UTF-8 without NUL, at most 1 MiB. Views into text/boundaries
expire on mutation/destruction; copied buffers own independent text/caret state.
The probe and focused tests exercise combining/emoji/flag/Indic/Hangul/CRLF cases,
malformed input, failed edits and retained runtime ownership. The ICU release's
Unicode 18 grapheme test vectors provide boundary expectations; NUL vectors
are rejected under the engine's existing text-input policy. See
[Unicode-text evidence](../evidence/unicode-text.md) for counts and exact coverage.

This is a logical text mechanism. Grapheme clusters are not shaped glyphs, word
or line boundaries. M4c3b must establish measured layout, shaping/direction and
font coverage. Native caption timing is separate from
choosing safe reveal boundaries. M6 must integrate SDL input/IME and visual caret
mapping, and recover credential/profile/file encoding limits. A localized label
must never become a resource path, protocol value, behavior/save key or identity.

## M4c3b1 shaped run boundary

The C++ Font owner can now shape one uniform script/direction run with explicit
language. This adds no pack schema, Lua operation or font-selection manifest.
The caller must resolve the entry's locale before choosing run language; it
must not substitute the host locale. Paragraph bidi/script itemization and
surrounding shaping context are supplied by M4c3b2 below.

A shaped result owns glyph IDs, UTF-8 byte clusters, advances/offsets in 1/64
pixel units and break-safety flags. These are **shaping clusters**, not grapheme
cursor indices or a count of characters. A ligature can cover several graphemes;
a combining cluster can produce several glyphs. Reveal/caret logic must retain
TextBuffer's boundaries and coordinate with later layout/reshaping.

The initial coverage policy rejects missing required glyphs. Default-ignorable
characters follow HarfBuzz removal rules; unsupported presentation selectors do
not establish color/emoji support. There is no platform-font discovery, automatic
fallback or UI claim for a whole language. Font selection, wrapping, drawing and
Drawing checks still follow. Existing preview text remains on the native
legacy-byte path.

[Run-shaping evidence](../evidence/run-shaping.md) records the pinned library, original
Latin/Greek/Arabic fixture, explicit properties and remaining support limits.
No recovered game strings, rule providers or gameplay-save identities changed.

## M4c3b2 paragraph boundary

TextParagraph now resolves one unwrapped UTF-8 block into logical script/level
runs and a separate visual run order. The caller selects forced LTR/RTL or
first-strong with a stated LTR/RTL fallback. It never guesses from the host locale.
ICU handles bidi controls, isolates and embeddings before shaping; separators
and tabs still require block/line layout. Script_Extensions and base-owned
combining sequences determine script spans; paired brackets retain enclosing
script context. [Paragraph evidence](../evidence/paragraph-runs.md) specifies the
deterministic common/ambiguous-script rules and limits.

The selected catalog entry's language and an explicit Font feed shaping. Full
paragraph context reaches HarfBuzz for each byte range; clusters stay relative
to the original UTF-8 text. Missing required glyphs fail the candidate, without
silently retrying the owner default or using system fonts. Default/custom packs
will share this mechanism when preview integration lands. No pack field, font
manifest, Lua operation or saved gameplay identity was added.

These are unwrapped paragraph results, not caret stops. M4c3b3 adds the line
mechanism below. Font fallback and positioned drawing
remain pending.

## M4c3b3 wrapped text boundary

TextParagraph can now find locale-specific ICU break opportunities and wrap by
shaped advance width. It uses the selected entry's language, not the host locale.
Line opportunities stay on complete graphemes. If a word cannot fit, emergency
breaks may override word/glue restrictions but never split a grapheme. A single
over-wide grapheme reports overflow; missing glyphs remain errors.

Lines retain source byte ranges and absolute glyph clusters. Trailing ASCII
spaces/bidi controls remain in line metadata while contributing no painted width.
ICU derives line bidi/whitespace levels from the full paragraph; the font shaper
recomputes each line's glyph range. Context stays within resolved paragraph
level runs, preserving Arabic joining across soft wraps. A failed candidate
returns no partial layout and does not select another catalog or provider.

Discretionary hyphen insertion, hard-block splitting, alignment,
positioned UI drawing and visual caret/IME behavior are not supplied here.
[Wrapping evidence](../evidence/text-wrapping.md) specifies the greedy policy, resource
limits, original fixtures and actual checks. Default/custom packs will share
this mechanism when preview integration lands. No catalog field, pack font
manifest, Lua operation or gameplay-save identity changed.

## M4c3b4 font fallback boundary

The C++ FontCascade now supplies explicitly ordered font bytes to paragraph/wrap
layout. A whole grapheme uses one covering face; adjacent choices coalesce before
shaping. Missing glyphs exposed by substitution can move the complete shaping
cluster to a later face. Final lines use selected-font metrics and preserve
paragraph shaping context. Exhausted coverage is an error; it never retries a
different catalog, locale or behavior provider. Other font/shaping errors also
remain errors. Language still comes from the selected catalog entry.

This mechanism adds no pack font manifest, Lua binding or automatic retail/system
font search. The C++ caller supplies files/order; pack-declared font ownership,
licensed distribution and selection will need an explicit future schema. The
existing catalog schema rejects undeclared fields. Default/custom packs will use
the same resolver when UI integration lands.

Results contain numeric positions and transient font slots, interpreted only
with that exact retained cascade. Slots are never string IDs, behavior IDs or
save keys. Future font-only presentation changes must remain independent of
gameplay fingerprints, like translation-only changes; that persistence contract
is still scheduled for M9. Equal point sizes do not establish equal ink bounds
or usable typography. [Fallback evidence](../evidence/font-fallback.md) records
coverage/work limits and original fixture checks. Positioned drawing is required
before claiming UI support.

## M4c3b5 drawing boundary

TextRenderer now draws visual-order shaped runs using their exact retained font
list, glyph IDs, offsets and advances. Per-face texture caches keep identical
glyph IDs in different fonts separate. UTF-8 bytes and cluster offsets are never
used as display widths or draw order. Positive shaping Y is converted to SDL's
downward axis; fractional pens accumulate before bitmap positions are floored.
The legacy byte renderer keeps its original baseline convention.

Selected/formatted catalog text uses this layout/drawing path while retaining
the selected entry's locale. Font/coverage errors never switch catalog/provider.
[Drawing evidence](../evidence/unicode-drawing.md) records pixel/lifetime checks and
limits. Explicit text inspection uses the developer shape/wrap probes.

## Strings and translation packs

Scripts use qualified string IDs and typed named arguments. Catalogs belong to
the content that defines those IDs. Validate placeholder types. A replacement
uses its provider's strings unless it
deliberately references a declared dependency's IDs.

Resolve the requested locale for that owner, then its declared default locale.
Missing keys after that are content errors with pack/key diagnostics. Do not
substitute unrelated default mission text for a missing custom string. M4a/M4b
implement the exact/default fallback and catalog selection above; formatting
and plurals are integrated through M4c2's typed formatting API.

A translation-only pack declares its target namespaces/dependencies and adds
locale entries without requiring a Lua VM. Replacing an existing locale/key
requires an explicit catalog replacement declaration. Resolve competing
providers as conflicts with the same explicit selection rule as behaviors.
Translation contributions do not replace rules or alter game identities.
