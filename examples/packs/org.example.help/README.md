# Login help translations

An original GPL-3.0-or-later example with no retail assets or recovered wording.
Version 2.0.0 contributes English and French text for the base pack's
`login.help.body`. C++ owns its reveal timing and presentation; this pack has
no Lua behavior. The preceding custom-help API is retired in base 0.59.0.

Enable it with `--pack DIRECTORY` in `--login` mode. Select French with
`--locale fr`; other UI labels fall back to the base catalogs. Supply explicit
`--fallback FONT_FILE` inputs when the retail font lacks a required glyph.
The example installs under `share/hacker-elite/examples/packs/`, with the GPL
text in `licenses/COPYING`.

Edit the catalogs and start a new window to load them. These translation-only
changes preserve gameplay identity. Use the same base/custom game-rule API for
actual gameplay replacements; UI flow and pacing are not script extension points.
