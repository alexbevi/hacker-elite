# Pack-owned plain catalog loading

The [current catalog schema](../content/manifest.md#implemented-m4a-manifest-and-plain-catalogs)
accepts plain JSON strings and defaults an object's omitted `format` to `plain`.
It removes `context` from entries and lookup results. The original M4a findings
below describe the earlier schema.

M4a adds a directory manifest reader, immutable UTF-8 catalog snapshot and
installed lookup probe. It implements a new content mechanism; it recovers no
native behavior or strings. No Ghidra session, retail input, script rule, UI flow
or saved state was used or changed. The normal application still uses the M3
developer text input. Native extraction and default-pack mapping follow later
in M4; the source checkout remains a read-only reference.

## Format and dependency choice

[CONTENT_PACKS.md](../content/manifest.md#implemented-m4a-manifest-and-plain-catalogs)
owns the implemented schema, fallback and error rules. JSON is selected for
plain catalogs as well as manifests. Semantic IDs, translator context and an
explicit message-format discriminator stay in one validated data structure.
Gettext was an earlier candidate; this slice does not add a PO/MO pipeline or
claim compatibility with its translation tooling. The initial `plain` kind has
no formatting syntax. Later named arguments/plurals need a formatter integration,
not a new ad hoc interpolation language. ICU's
[MessageFormat documentation](https://unicode-org.github.io/icu/userguide/format_parse/messages/)
is a reference for that decision, not a selected or linked dependency yet.

[JSON.cmake](../../cmake/JSON.cmake) pins nlohmann/json 3.12.0, confirmed against
the [official release](https://github.com/nlohmann/json/releases/tag/v3.12.0)
and [release index](https://json.nlohmann.me/home/releases/) on 2026-11-02:
`https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz`, SHA-256
`42f6e95cad6ec532fd372391373363b62a14af6d771056dbfc86160e6dfff7aa`.
The [official CMake target](https://json.nlohmann.me/integration/cmake/)
`nlohmann_json::nlohmann_json` is header-only. Upstream tests/install and implicit
JSON-to-C++ conversions are disabled; includes are marked as system headers.
No compiler/CMake minimum changes were needed. Its unmodified `LICENSE.MIT`
ships under `share/licenses/hacker-elite` and inside the macOS bundle.
[Additional header notices](../../LICENSES/nlohmann-json-NOTICES.txt) retain
Hedley, floating conversion and UTF-8 decoder attribution. The source's Abseil
C++11 fallback is excluded by this C++20 build; its attribution is recorded too.

The [parser callback API](https://json.nlohmann.me/features/parsing/parser_callbacks/)
is used to reject duplicate decoded keys before the DOM loses that distinction.
The callback also stops excessive nesting. Raw UTF-8 and JSON escape validation
come from the pinned parser. Its normal parse-error text can contain invalid
input bytes; the adapter instead reports
[parse-error byte/code fields](https://json.nlohmann.me/api/basic_json/parse_error/).
The public tests caught and verified that diagnostic boundary.

## Runtime ownership and checks

[ContentPack](../../src/content/content_pack.h) owns identity/provenance and all
declared message maps. It borrows no file handles or JSON DOM data. Loading
validates the entire staged value before returning it; lookup returns owned
text/context/locale and a fallback flag. It does not consult Resources, SDL,
Lua or a registry of other packs. It reuses the existing bounded filesystem
read/path-display utilities, without importing retail archive lookup policy.

[catalog_probe.py](../../tests/catalog_probe.py) builds original synthetic packs
and exercises the installed CLI boundary. Checks cover UTF-8/combining/emoji
preservation, exact/default fallback, empty translations, literal braces,
namespace/missing-key diagnostics, unsupported schemas/features, eager catalog
validation, portable paths, symlinks, duplicate keys, invalid UTF-8/JSON and
input limits. A C++ lifecycle check mutates/removes its own fixture files and
proves that the old snapshot and copied results remain usable after a failed
replacement. Conditional symlink/case-collision checks report explicit skips
when the host cannot construct those fixtures.

[historical slice log](../STATUS.md#historical-checks) records local build/install, sanitizer, offline
and workflow checks. CI configuration is separate from actual platform results.
These checks do not prove multi-pack resolution, translation replacements,
formatting/plurals, Unicode UI layout or native English parity. M4 remains in
progress until its remaining contracts are implemented and checked.
