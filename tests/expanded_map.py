# SPDX-License-Identifier: GPL-3.0-or-later

import shutil
import subprocess
import sys
import tempfile
from login_fixture import assert_returning_agent_preferences, returning_agent_command
from pathlib import Path

from catalog_fixture import catalog_fixture, message, write_json
from font_fixture import font_bytes
from gameplay_pack_fixture import gameplay_pack
from hud_header import fixtures as header_fixtures
from tiff_probe import tiff


def fixtures(root, base):
    header_fixtures(root, base)
    fonts = root / "fonts"
    fonts.mkdir()
    (fonts / "dungeon.ttf").write_bytes(font_bytes(positive_bearing_caption=True))
    for name, colour in [("worldmaplarge", (20, 40, 60)), ("worldmaplarge_defcon", (70, 90, 110))]:
        (root / f"graphics/{name}.tif").write_bytes(tiff(8, 8, 3, bytes(colour) * 64))
    (root / "graphics/worldmapsmall.tif").write_bytes(tiff(188, 100, 3, bytes((20, 40, 60)) * 188 * 100))
    for name, locale, entries in [
        ("french", "fr", {"map.expanded.connection-saved": "Café", "map.expanded.save.label": "Garder",
                           "map.expanded.save.tooltip": "Garder le trajet",
                           "session.host.internal": "Café interne",
                           "map.location.owner": {"format": "icu-mf1", "text": "Propriétaire : {owner}",
                                                  "arguments": {"owner": "string"}}}),
        ("bad-label", "en", {"map.expanded.save.label": "\U0010ffff"}),
        ("bad-tip", "en", {"map.expanded.save.tooltip": "\U0010ffff"}),
        ("bad-status", "en", {"map.expanded.connection-saved": "\U0010ffff"}),
        ("bad-status-layout", "en", {"map.expanded.connection-saved": "Two\nlines"}),
        ("bad-route-text", "en", {"session.host.internal": "\U0010ffff"}),
    ]:
        target = root / ("expanded-" + name)
        target.mkdir()
        manifest, _, _ = catalog_fixture(target)
        manifest.update({
            "id": "org.example.expanded-text", "requires": ["catalogs-v1", "translations-v1"],
            "default_locale": None, "catalogs": {},
            "dependencies": {"hacker-elite": "0.1.0"},
            "translations": [{"namespace": "hacker-elite", "locale": locale,
                              "path": f"locales/{locale}.json",
                              "replaces": list(entries) if locale == "en" else []}],
        })
        if locale == "fr":
            manifest["requires"].append("messageformat-v1")
        write_json(target / "manifest.json", manifest)
        write_json(target / f"locales/{locale}.json", {
            "format_version": 1, "locale": locale,
            "messages": {key: value if isinstance(value, dict) else message(value) for key, value in entries.items()},
        })
    for name, feature in [("feature", "desktop-expanded-map-v1"), ("snapshot", "desktop-route-snapshot-v1"),
                          ("edit", "desktop-route-edit-v1"), ("target", None)]:
        target = root / ("expanded-retired-" + name)
        manifest = gameplay_pack(target)
        manifest["dependencies"] = {"hacker-elite": "0.1.0"}
        if feature:
            manifest["requires"].append(feature)
        manifest["behaviors"] = {"old.map": {
            "script": "scripts/map.lua", "state_schema": None,
            "exports": {
                "present": {"function": "present", "arguments": ["integer", "boolean", "boolean", "boolean", "boolean"], "result": "string"},
                "advance": {"function": "advance", "arguments": ["integer"], "result": "boolean"},
                "activate": {"function": "activate", "arguments": ["string", "string", "boolean", "integer", "number"], "result": "nil"},
            },
        }}
        manifest["replacements"] = {"hacker-elite:desktop.expanded-map": "old.map"}
        write_json(target / "manifest.json", manifest)
        (target / "scripts/map.lua").write_text(
            'return {present=function() return "white" end, advance=function() return false end, activate=function() return nil end}',
            encoding="utf-8",
        )


def app_checks(app, root, data, base):
    profiles = root / "active"
    preferences = root / "expanded-app-preferences"
    preferences.mkdir()
    before = {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.iterdir()}
    args = [app, "--smoke-test", "--login", "macos", str(root), data, base,
            "--profiles", str(profiles), "--preferences", str(preferences),
            "--fallback", str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf")]
    result = subprocess.run(returning_agent_command(args), cwd=root, capture_output=True, text=True, timeout=40)
    assert result.returncode == 0 and not result.stderr, result.stderr
    for name, expected in [("feature", "desktop-expanded-map-v1"), ("snapshot", "desktop-route-snapshot-v1"),
                           ("edit", "desktop-route-edit-v1"), ("target", "desktop.expanded-map")]:
        result = subprocess.run(returning_agent_command(args + ["--pack", str(root / ("expanded-retired-" + name))]),
                                cwd=root, capture_output=True, text=True, timeout=40)
        assert result.returncode == 1 and expected in result.stderr, result.stderr
    assert before == {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.iterdir()}
    assert_returning_agent_preferences(preferences)
    print("App login startup/close and retired expanded-map API rejection passed")


if __name__ == "__main__":
    contract, data, base = (str(Path(value).resolve()) for value in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite expanded map ") as directory:
        root = Path(directory)
        fixtures(root, Path(base))
        shutil.copyfile(Path(__file__).parent / "lua/scenarios/map_trace.lua", root / "map_trace.lua")
        font = Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf"
        result = subprocess.run(
            [contract, str(root), data, base, str(font)],
            cwd=root,
            check=False,
            capture_output=True,
            text=True,
            encoding="utf-8",
            timeout=280,
        )
        assert "map-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
        if "--app" in sys.argv:
            app_checks(str(Path(sys.argv[sys.argv.index("--app") + 1]).resolve()), root, data, base)
