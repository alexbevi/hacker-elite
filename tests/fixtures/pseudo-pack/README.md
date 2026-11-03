# Original pseudo-locale pack

This GPL-3.0-or-later fixture contains original text, not Uplink captions. Its
`en` and `en-xa` catalogs use the production manifest/formatter schema. It is
test content and is not installed as a game pack. See the [license](../../../COPYING).

`sample.queue` expands accented vowels, adds bracket/padding markers and contains
decomposed acute sequences. Both catalogs preserve the typed `user`/`count`
signature and `one`/`other` plural branches. Arguments stay literal and are not
pseudo-translated. `sample.reveal` brackets a caller-supplied combining grapheme.
`sample.default` is deliberately absent from `en-xa`, exercising English fallback.

The pseudo-primary/fallback font profiles are original rectangles with ASCII/
accent aliases, described in [the fixture inventory](../README.md). They establish
geometry and coverage errors, not readable typography. Catalog content remains
ordinary UTF-8; no automatic pseudo-translation occurs in the engine.

After building, run `ctest --preset dev -R '^pseudo-locale'`. The C++ contract
checks formatting, expansion, wrapping, safe reveal and exact pixels. The Python
check copies this pack to a Unicode/spaces path and connects the actual catalog
probe, text probe and application window. Installed CI runs the same script with
installed executables/data. Native base strings and catalog-driven login remain M4d.
