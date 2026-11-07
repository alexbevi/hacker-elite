# Base content pack

`org.hackerelite.base` version `0.59.0` contains recovered game rules, catalogs
and the remaining legacy UX providers. C++ now owns login help's trigger,
qualified catalog lookup and fixed 50-ms-per-grapheme cadence. Its Lua behavior
and `login-help-v1` host are retired. [Provenance](provenance/login-help.json)
retains the native mapping and identifies the C++ owner. Catalog-only help
translations remain supported without changing gameplay identity.

Runtime contract v59 changes the resolved gameplay identity; preceding v58
profiles/sessions reject unchanged. Remaining UX providers below retain their
versioned implementation history and will move to C++ under the ownership plan.

`scripts/login_exit.lua` owns immediate login Exit through `activate() -> nil`.
It uses `login-exit-v1` and stages `request_close` until a successful return.
[Exit provenance](provenance/login-exit.json) records the native callback and
shutdown boundary. Custom providers can suppress close or show their own catalog
message, using the same public host API. M6c2a introduced runtime contract v3.
Authored `ui.action.failed.title`/`.body` report runtime action failures without
embedding technical diagnostics or entered values.

The three navigation scripts request loading Name, New User or Options through
`login-navigation-v1`. Runtime contract v4 marks these scoped hosts. Code is not
exposed. [Navigation provenance](provenance/login-navigation.json) records the
native callbacks; destination work remains pending, with authored unavailable
feedback until real consumers migrate. No profile, timer or first-time state is
fabricated by these requests.

`scripts/login_select_agent.lua` requests Name, PASSWORD and 50-ms field reveal
through `login-roster-v1` and `select(string) -> nil`. The host stages a field pair
or scoped plain message until successful return. M7a2b introduced runtime contract
v5 for that surface; Code and paths are not exposed to Lua.
[Roster provenance](provenance/login-roster.json) records native row/selection
and text-button anchors. Authored `ui.roster.failed.title`/`.body` report scan or
text-preparation failure without names. Selection reads no profile contents.

`scripts/login_retire_agent.lua` owns prompt membership/255-byte budget,
confirmation/rejection IDs, empty Yes skip and retire-before-refresh requests.
It uses `login-retirement-v1`, activate/confirm string-to-nil exports and current
runtime contract v6. Yes closes before rereading full current Name; Code stays
private. [Retirement provenance](provenance/login-retirement.json) records native
anchors and the Unicode prefix/staging adaptations. The authored
`ui.retirement.unavailable.title`/`.body` report missing explicit storage selections.
Checked file failures add no dialog; the default still refreshes the roster.

The English catalog has 23 messages recovered from the Linux retail login,
retirement dialogs and shared message-box responses. Those also appear in the
GPL ScummVM Uplink source identified by the manifest. Three further labels come
from the authorization image. The authored `en-xa` catalog expands those messages
for layout checks. Both keep semantic IDs independent of
native control names, resource paths and user/profile values.

Two authored standalone messages, `ui.input.rejected.title` and `.body`, supply
input rejection feedback in both catalogs. They contain no entered values or
technical diagnostics and have no native wording claim.
[Input provenance](provenance/login-input.json) records their origin.

`login.help.body` preserves two explicit English line breaks. The two retirement
prompts take a named string argument, `agent`. ICU doubled apostrophes keep the
native quotes around that value; caller values remain literal. A translator may
reorder the argument while retaining its name/type. The Retire sidebar label and
dialog title have separate IDs, and the two Retire tooltips preserve their native
singular/plural distinction.

All entries validate before lookup, so the probe needs explicit ICU data even
when requesting a plain entry. Use `--format` with an empty argument object for
plain text. Absent locales fall back to English; font coverage is a later layout
decision and must not select a different catalog.

The pack version is independent of the native reference footer `1.55`. Empty
fields, agent names, the masked `PASSWORD` placeholder, IDs/paths and version
data are not translations. The localized preview draws catalog text
in a themed panel instead of the English authorization/Proceed bitmaps. The
reference English preview retains those images; use `--localized` when editing
base English captions. The unsupported dumb-client branch remains outside scope.

Repository evidence is in `docs/evidence/login-strings.md` and its JSON inventory.
Installation includes the inventory and dated source revision under `provenance/`,
and project license/notices under `licenses/`. The GPL license covers this source-derived
catalog adaptation and authored pseudo text; it does not re-license Uplink's
native wording. Preserve the recorded origin and the project's distribution
boundary when publishing derived content.
