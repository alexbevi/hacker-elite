# Base content pack

`hacker-elite` supplies the default game rules, data, screens and English
catalog. [The game entry](src/app/main.lua) selects views and maps input
for [migrated screens](../../docs/content/runtime.md#game-entry).

- `manifest.json` declares identity, dependencies, features and behavior exports.
- `src/game/` groups rules by domain, including [banking](src/game/bank/).
- `src/ui/` contains screens and shared widgets.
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
