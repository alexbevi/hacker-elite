# Base content pack

`org.hackerelite.base` supplies the default Lua game rules/data and the English
catalog. C++ owns UI/UX flow, presentation timing, decoding and storage.

- `manifest.json` declares identity, dependencies, features and behavior exports.
- `scripts/` implements the selected rules.
- `locales/en.json` owns display text and named formatting arguments.
- `licenses/` in an installed pack contains the project notices and license.

Default and replacement providers use the same public activation API. See the
[pack guide](../../docs/CONTENT_PACKS.md) for contracts and the
[runtime inventory](../../docs/runtime-inventory.md) for current ownership.

The manifest retains author, license and source attribution. Native wording is
not re-licensed by its catalog adaptation; see the project's [NOTICE](../../NOTICE).

Reverse-engineering findings belong to the repository's
[native evidence](../../docs/evidence/README.md). Test inventories live under
`tests/fixtures` or in the evidence record that owns their independent expected
values. They are development inputs, not pack requirements.
