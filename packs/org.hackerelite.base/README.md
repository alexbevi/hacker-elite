# Base content pack

This is the first text-only subset of `org.hackerelite.base`, version `0.1.0`.
It uses the same catalog reader and selection rules as custom packs. It contains
no Lua providers and does not activate a login flow. Native preview integration
follows in M4d2; behavior registration follows in M5.

The English catalog has 23 messages recovered from the Linux retail login,
retirement dialogs and shared message-box responses. Wording also appears in the
GPL ScummVM Uplink source identified by the manifest. The authored `en-xa` catalog
expands those messages for layout checks. Both keep semantic IDs independent of
native control names, resource paths and user/profile values.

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
data are not translations. English embedded in the authorization panel and
Proceed bitmap still needs localized presentation. This pack alone does not
localize those pixels or implement the unsupported dumb-client branch.

Repository evidence is in `docs/evidence/login-strings.md` and its JSON inventory.
Installation includes the inventory and dated source revision under `provenance/`,
and project license/notices under `licenses/`. The GPL license covers this source-derived
catalog adaptation and authored pseudo text; it does not re-license Uplink's
native wording. Preserve the recorded origin and the project's distribution
boundary when publishing derived content.
