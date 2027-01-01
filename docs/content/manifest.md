# Pack manifests

[Content pack contracts](../CONTENT_PACKS.md)

## Default and custom content

The default pack ID is `hacker-elite`. During development its version remains
`0.1.0`. The former ID `org.hackerelite.base` is reserved. Update dependencies,
translation namespaces, qualified keys and replacement targets in custom packs
together. Only the [save reader](sessions.md#saves-and-compatibility) accepts
the old owner.

The pack contains recovered native
policy and text. Custom packs use the same registration, lookup and
validated host operations. The engine dispatches a behavior by ID through the
resolved content set. It must not bypass that lookup to call the default rule.

A custom pack can add missions, replace declared behaviors or views, supply
translations, or combine those contributions. It can use the mechanics exposed by the host
API. New mechanics may require C++ work. Replacing a rule does not replace
engine ownership, file parsing or state-integrity checks.

Default-pack parity checks select the reference locale/catalogs with custom
gameplay and translation overrides disabled. Custom-pack tests establish
extension contracts, not native parity. Preserve native evidence separately
from intentional custom changes.

## Structure and manifest

Each pack has a root `manifest.json`. See the [base pack](../../packs/hacker-elite/manifest.json)
for a complete example. Paths use `/` and stay within the pack root.
Declare [translations and dependencies](catalogs.md#implemented-m4b-translation-selection),
[behavior providers](runtime.md#implemented-m5b1-behavior-candidates),
[views](runtime.md#presentation-views) and the optional [game entry](runtime.md#game-entry)
explicitly. A dependency alone does not authorize replacement.

## Mission declarations

Add `mission-contributions-v1` to `requires` alongside `behaviors-v1` and
declare a `missions` object with 1 to 256 entries. Each key is a local mission
ID using the behavior ID rules. Each value names a behavior declared in the
same manifest. For example, `"missions": {"survey": "survey-job"}` refers to
the local `survey-job` behavior.

The selection qualifies both IDs with the pack ID. Two packs can declare
`survey` independently. Duplicate local IDs and missing behaviors fail at
load. Registration only resolves declarations. It leaves Lua activation and
gameplay dispatch to the caller and adds no playable offers. The game's pack
contract supplies the field and feature to the shared reader, which resolves
the registered behavior IDs. Mission declarations enter the pack gameplay
record and affect the resolved gameplay
fingerprint through the pack digest. The pack probe lists resolved missions
alongside the gameplay record when contributions are selected.

### Validate before play

Run `hacker-elite-pack-probe --validate-missions DATE PACK_DIRECTORY...
--icu ICU_DATA_FILE` with the same pack directories you plan to enable. Use a
representative unsigned game timestamp for `DATE`. The command reports each
qualified mission, its selected behavior provider and script file, and whether
`offer` supplied a candidate at that date.

The probe checks the declared claim and optional deadline signatures. Lua
activation verifies the exported functions, then the probe runs `offer` and
formats the submitted catalog keys with the same arguments as the game. Test
additional dates for conditional offers. The probe has no session world, so
verify real targets, mailbox delivery, progress and deadlines in play.

<a id="implemented-m4a-manifest-and-plain-catalogs"></a>

## Manifest and plain catalogs

The catalog probe reads one directory and validates every declared catalog
before publishing a text snapshot. It neither scans for packs nor runs Lua.
Unknown fields, unsupported format versions and unknown required features fail.
The [manifest reader](../../src/content/content_pack.cpp) validates the format
and checks supported game feature IDs against the
[Hacker Elite registry](../../src/game/pack_features.cpp). It checks feature
prerequisites before reading catalog files and Lua sources. The game adapter also
supplies the former pack ID reservation and the format labels used for
gameplay fingerprints. [Save loading](sessions.md#saves-and-compatibility)
owns the translation of saved references.

The base gameplay manifest can declare `feature_prerequisites` as an inline
object or a pack-relative path to a JSON file containing that object. Each key
is a supported feature ID. Each value lists prerequisite clauses that the
pack's own `requires` must satisfy. A clause can name one feature or a list
of alternatives, of which at least one must be present.

Only the configured base pack can supply this policy. The
[bundled table](../../packs/hacker-elite/feature-prerequisites.json) defines
the game's prerequisites and provides the build's fallback for single-pack
probes and selections whose base manifest predates the table. The engine
recognizes the fallback's feature IDs along with native features that have
no prerequisites. A mounted table resolves against that supported set.
The base pack's gameplay fingerprint uses the parsed table, so moving
between inline and file-backed declarations preserves its identity. Editing
other manifest fields requires no CMake regeneration.

An original example manifest, containing no recovered game content:

```json
{
  "format_version": 1,
  "requires": ["catalogs-v1"],
  "id": "org.example.training",
  "version": "1.0.0",
  "title": "Training example",
  "default_locale": "en",
  "catalogs": {
    "en": "locales/en.json",
    "fr": "locales/fr.json"
  },
  "provenance": {
    "author": "Example author",
    "license": "CC0-1.0",
    "source": "Original example text"
  }
}
```

All shown fields are required. A plain catalog pack declares `requires`
as `["catalogs-v1"]`.
`format_version` is integer 1, not a string,
float or boolean. The reader validates provenance fields as nonempty text; it
does not independently verify authorship or redistribution rights.

Pack IDs contain one or more dot-separated segments. Each starts with `a-z`,
contains lowercase ASCII letters/digits/hyphens and ends with a letter/digit.
An ID is at most 128 bytes. Release versions have three decimal components,
each at most nine digits, without leading zeroes except `0`. Prereleases, build
metadata and version ranges are not implemented. Title is nonempty UTF-8 text,
at most 1,024 bytes. Author/source allow 4,096 bytes each; license allows 1,024.

Locale IDs use lowercase ASCII: a two/three-letter language, optional four-letter
script, then optional two-letter or three-digit region. Examples are `en`,
`fr-ca`, `es-419` and `zh-hant-tw`. This is a deliberately
limited spelling contract, not a full BCP 47 parser or a claim of language
support. Aliases, extensions and underscore-separated OS locale names fail.
Locale identifiers stay independent of host number/date locale settings.

The default locale must have a declared catalog. Each declaration has a distinct
relative path, with lowercase ASCII letter/digit/`-`/`_`/`.` components separated
by `/`. Empty components, `.`/`..`, trailing dots, Windows device stems,
backslashes and absolute paths fail. Paths allow at most 240 bytes/16 components.
Actual component spelling must match, including on a case-insensitive host;
ambiguous ASCII case variants fail. The explicitly selected root is canonicalized.
Below it, symlinks fail and resolved paths must remain inside the root. The reader
inspects declared paths; it does not validate every unused file in a directory.

The corresponding `locales/en.json`:

```json
{
  "format_version": 1,
  "locale": "en",
  "messages": {
    "training.greeting": "Welcome, pilot!"
  }
}
```

Catalogs require exactly these fields and must match their declared locale.
Message IDs are local to the owning pack. They contain dot-separated segments
starting with `a-z`, followed by lowercase ASCII letters/digits/`-`/`_`, with a
128-byte total limit. `:` is reserved for qualifying a lookup ID. This example
is addressed as `org.example.training:training.greeting`.

The declared `locales/fr.json` can translate that entry:

```json
{
  "format_version": 1,
  "locale": "fr",
  "messages": {
    "training.greeting": "Bienvenue, pilote !"
  }
}
```

Plain messages may be JSON strings, as shown above, or objects with required
`text` and optional `format`. The default format is `plain`, so `"Welcome!"`,
`{"text": "Welcome!"}` and `{"format": "plain", "text": "Welcome!"}` are equivalent.
Objects remain useful for formatted messages with named arguments below.
`context` is no longer supported; remove it from existing catalogs. Unknown
object fields fail validation. These forms apply to owned catalogs and
translation contributions under `format_version: 1` and `catalogs-v1`.

Braces and `%` sequences remain literal in plain text. Plain entries cannot
declare `arguments`. Text allows 65,536 UTF-8 bytes, including empty text;
NUL is rejected. A catalog can contain at most 65,536 messages. The default
catalog must contain at least one; other locales may contain any subset of its
IDs, but may not introduce IDs absent from the default. String and object
spellings do not affect format/signature compatibility or provider selection.

Lookup tries the exact requested locale/key, then the owner's declared default
locale/key. There is no implicit parent-locale search: requesting `fr-ca` does
not select `fr`. The returned value reports the actual locale and whether it
used fallback. Empty translated text is a successful lookup. A missing key or
wrong namespace is an error that identifies the owner and key; it never selects
another pack's text. Default/custom pack IDs use the same reader.

JSON must be UTF-8. Comments, trailing commas, duplicate object keys, malformed
UTF-8 and unpaired surrogate escapes fail. A parser callback rejects duplicate
decoded keys before object insertion and limits nesting to 32 levels. Manifest
input is limited to 1 MiB, each catalog to 8 MiB, and the manifest plus all
catalog inputs to 64 MiB. At most 256 locale declarations are allowed. These
are input limits, not a bound on total parser allocations. Parse diagnostics
report the file, byte offset and error code without echoing invalid input bytes.

Snapshots own all loaded messages; results own their strings. Edits apply when
the caller successfully loads/replaces a complete snapshot. No file is read
during lookup. The directory must stay stable during loading; these filesystem
checks are not a sandbox against concurrent hostile path replacement.

Use the installed `hacker-elite-catalog-probe` to validate the example and report
a lookup as UTF-8 JSON:

```sh
hacker-elite-catalog-probe /path/to/training-pack fr org.example.training:training.greeting
```

Its output includes pack/version, requested/selected locale, key, fallback
and text. Exit 0 means the selected pack validated and the lookup succeeded;
errors exit 1 and usage errors exit 2. A missing or broken
declared catalog fails even when the requested locale would not need it.

[Catalog evidence](../evidence/catalogs.md) records the dependency choice
and validation limits.
