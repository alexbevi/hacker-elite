# Custom login briefing

An original GPL-3.0-or-later example with no retail assets or native game wording.
It replaces `org.hackerelite.base:login.help`, uses its own `help.body` catalog,
and requests 30 ms per grapheme. English and French are included.

Enable this directory with `--pack DIRECTORY` in `--login` mode. Select French
with `--locale fr`; base labels fall back to English. Supply explicit fallback
fonts if the chosen game font lacks a required glyph. The engine does not discover
host fonts. The example installs under `share/hacker-elite/examples/packs/`,
including the project GPL text in `licenses/COPYING`.

Edit the Lua rule or catalogs without rebuilding C++. Start a new window to load
the changes; an active selection keeps its original source/text snapshot.
Directory packs can be copied with all declared files. ZIP/package discovery,
online distribution, mission mechanics and save migration remain later work.
