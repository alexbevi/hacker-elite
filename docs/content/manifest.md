# Pack manifests

[All content contracts](../CONTENT_PACKS.md). Read only the affected domain.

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
packs/org.hackerelite.base/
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

## Implemented M4a manifest and plain catalogs

The probe accepts one explicitly selected directory. It reads `manifest.json`
and all declared catalogs before publishing a text snapshot. It does not scan
for enabled packs, select competing providers or load Lua. The fields below are
the implemented subset of the broader manifest design above. Unknown fields,
format versions and required features fail. M5 must version any incompatible
change when it freezes the script/manifest contract.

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

All shown fields are required. A pack using only M4a fields declares `requires`
as `["catalogs-v1"]`; the M4b extension below enables two additional fields.
`format_version` is integer 1, not a string,
float or boolean. The reader validates provenance fields as nonempty text; it
does not independently verify authorship or redistribution rights.

Pack IDs contain at least two dot-separated segments. Each starts with `a-z`,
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

M4b adds translation contributions, explicit catalog replacement/conflicts and
dependencies below. Named arguments, plurals and GUI text remain later M4 slices.
There is no shipped base pack yet. Native caption extraction must still record
use-site evidence, qualified IDs and distribution provenance before replacing
M3's temporary text file. [Catalog evidence](../evidence/catalogs.md) records the
dependency choice and validation limits.
