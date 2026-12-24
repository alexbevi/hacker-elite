# SPDX-License-Identifier: GPL-3.0-or-later

import shutil
import subprocess
import sys
import tempfile
from login_fixture import assert_returning_agent_preferences, returning_agent_command
from pathlib import Path

from catalog_fixture import catalog_fixture, message, write_json
from gameplay_pack_fixture import gameplay_pack
from hud_header import fixtures as header_fixtures
from tiff_probe import tiff


def fixtures(root, base):
    header_fixtures(root, base)
    for name, color in [
        ("worldmapsmall", (20, 40, 60)),
        ("worldmapsmall_defcon", (70, 90, 110)),
    ]:
        (root / f"graphics/{name}.tif").write_bytes(
            tiff(188, 100, 3, bytes(color) * 188 * 100)
        )
    for name, locale, entries in [
        ("french", "fr", {"map.disconnect.label": "Déconnecter", "map.compact.tooltip": "Agrandir la carte",
                           "map.disconnect.tooltip": "Fermer la connexion"}),
        ("bad-label", "en", {"map.disconnect.label": "\U0010ffff"}),
        ("bad-map-tip", "en", {"map.compact.tooltip": "\U0010ffff"}),
        ("bad-disconnect-tip", "en", {"map.disconnect.tooltip": "\U0010ffff"}),
    ]:
        target = root / ("map-" + name)
        target.mkdir()
        manifest, _, _ = catalog_fixture(target)
        manifest.update({
            "id": "org.example.map-text", "requires": ["catalogs-v1", "translations-v1"],
            "default_locale": None, "catalogs": {},
            "dependencies": {"hacker-elite": "0.1.0"},
            "translations": [{"namespace": "hacker-elite", "locale": locale,
                              "path": f"locales/{locale}.json",
                              "replaces": list(entries) if locale == "en" else []}],
        })
        write_json(target / "manifest.json", manifest)
        write_json(target / f"locales/{locale}.json", {
            "format_version": 1, "locale": locale,
            "messages": {key: message(value) for key, value in entries.items()},
        })
    for name, feature in [("feature", True), ("target", False)]:
        target = root / ("map-retired-" + name)
        manifest = gameplay_pack(target)
        manifest["dependencies"] = {"hacker-elite": "0.1.0"}
        if feature:
            manifest["requires"].append("desktop-compact-map-v1")
        manifest["behaviors"] = {"old.map": {
            "script": "scripts/flow.lua", "state_schema": None,
            "exports": {
                "advance": {"function": "advance", "arguments": ["integer"], "result": "boolean"},
                "activate": {"function": "activate", "arguments": ["string", "boolean"], "result": "nil"},
            },
        }}
        manifest["replacements"] = {"hacker-elite:desktop.compact-map": "old.map"}
        write_json(target / "manifest.json", manifest)
        (target / "scripts/flow.lua").write_text(
            "return {advance=function(elapsed) return elapsed>100 end, activate=function() return nil end}",
            encoding="utf-8",
        )


def app_checks(app, root, data, base):
    profiles = root / "active"
    preferences = root / "map-app-preferences"
    preferences.mkdir()
    before = {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.iterdir()}
    args = [app, "--smoke-test", "--login", "macos", str(root), data, base,
            "--profiles", str(profiles), "--preferences", str(preferences),
            "--fallback", str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf")]
    result = subprocess.run(returning_agent_command(args), cwd=root, capture_output=True, text=True, timeout=40)
    assert result.returncode == 0 and not result.stderr, result.stderr
    for name, expected in [("feature", "desktop-compact-map-v1"), ("target", "desktop.compact-map")]:
        result = subprocess.run(returning_agent_command(args + ["--pack", str(root / ("map-retired-" + name))]),
                                cwd=root, capture_output=True, text=True, timeout=40)
        assert result.returncode == 1 and expected in result.stderr, result.stderr
    assert before == {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.iterdir()}
    assert_returning_agent_preferences(preferences)
    print("App login startup/close and retired compact-map API rejection passed")


if __name__ == "__main__":
    contract, data, base = [str(Path(x).resolve()) for x in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix="hacker élite compact map ") as temp:
        fixtures(Path(temp), Path(base))
        tests = Path(__file__).parent
        shutil.copyfile(tests / "lua/scenarios/compact_map.lua", Path(temp) / "compact_map.lua")
        replacement = tests / "fixtures/view-packs/alternate-map"
        shutil.copytree(replacement, Path(temp) / "map-alternate")
        invalid = Path(temp) / "map-invalid"
        shutil.copytree(replacement, invalid)
        script = invalid / "src/ui/widgets/compact_map.lua"
        script.write_text(script.read_text().replace('connected and "disconnect" or "expand"', '"disconnect"'))
        result = subprocess.run(
            [
                contract,
                temp,
                data,
                base,
                str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf"),
            ],
            cwd=temp,
            capture_output=True,
            encoding="utf-8",
            timeout=130,
            check=False,
        )
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
        if "--app" in sys.argv:
            app_checks(str(Path(sys.argv[sys.argv.index("--app") + 1]).resolve()), Path(temp), data, base)
