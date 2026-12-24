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
    for name in ["email", "mission"]:
        for suffix, color in [
            ("", (220, 0, 0)),
            ("_h", (0, 0, 220)),
            ("_c", (0, 220, 0)),
        ]:
            (root / f"graphics/hud/{name}{suffix}.tif").write_bytes(
                tiff(24, 24, 3, bytes(color) * 24 * 24)
            )
    for name, locale, entries in [
        ("french", "fr", {
            "hud.notification.message.tooltip": message("Lire ce message"),
            "hud.notification.mission.tooltip": message("Voir cette mission"),
            "hud.notification.message.hover": {
                "format": "icu-mf1", "text": "De {sender} : {subject}",
                "arguments": {"subject": "string", "sender": "string"},
            },
        }),
        ("bad-tip", "en", {"hud.notification.mission.tooltip": message("\U0010ffff")}),
    ]:
        target = root / ("notifications-" + name)
        target.mkdir()
        manifest, _, _ = catalog_fixture(target)
        manifest.update({
            "id": "org.example.notification-text",
            "requires": ["catalogs-v1", "translations-v1", "messageformat-v1"],
            "default_locale": None, "catalogs": {},
            "dependencies": {"hacker-elite": "0.1.0"},
            "translations": [{"namespace": "hacker-elite", "locale": locale,
                              "path": f"locales/{locale}.json",
                              "replaces": list(entries) if locale == "en" else []}],
        })
        write_json(target / "manifest.json", manifest)
        write_json(target / f"locales/{locale}.json", {
            "format_version": 1, "locale": locale, "messages": entries,
        })
    for name, feature in [("feature", "desktop-notifications-v1"),
                          ("sounds", "desktop-notifications-sounds-v1"), ("target", None)]:
        target = root / ("notifications-retired-" + name)
        manifest = gameplay_pack(target)
        manifest["dependencies"] = {"hacker-elite": "0.1.0"}
        if feature:
            manifest["requires"].append(feature)
        manifest["behaviors"] = {"old.notifications": {
            "script": "scripts/flow.lua", "state_schema": None,
            "exports": {
                "duration": {"function": "duration", "arguments": ["string", "string"], "result": "integer"},
                "activate": {"function": "activate", "arguments": ["string", "integer", "integer", "boolean"], "result": "nil"},
                "arrive": {"function": "arrive", "arguments": ["string", "integer", "integer"], "result": "nil"},
            },
        }}
        manifest["replacements"] = {"hacker-elite:desktop.notifications": "old.notifications"}
        write_json(target / "manifest.json", manifest)
        (target / "scripts/flow.lua").write_text(
            "return {duration=function() return 1000 end, activate=function() return nil end, arrive=function() return nil end}",
            encoding="utf-8",
        )


def app_checks(app, root, data, base):
    profiles = root / "active"
    preferences = root / "notification-app-preferences"
    preferences.mkdir()
    before = {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.iterdir()}
    args = [app, "--smoke-test", "--login", "macos", str(root), data, base,
            "--profiles", str(profiles), "--preferences", str(preferences),
            "--fallback", str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf")]
    result = subprocess.run(returning_agent_command(args), cwd=root, capture_output=True, text=True, timeout=40)
    assert result.returncode == 0 and not result.stderr, result.stderr
    for name, expected in [("feature", "desktop-notifications-v1"),
                           ("sounds", "desktop-notifications-sounds-v1"), ("target", "desktop.notifications")]:
        result = subprocess.run(returning_agent_command(args + ["--pack", str(root / ("notifications-retired-" + name))]),
                                cwd=root, capture_output=True, text=True, timeout=40)
        assert result.returncode == 1 and expected in result.stderr, result.stderr
    assert before == {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.iterdir()}
    assert_returning_agent_preferences(preferences)
    print("App login startup/close and retired notification API rejection passed")


if __name__ == "__main__":
    contract, data, base = [str(Path(x).resolve()) for x in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix="hacker élite notifications ") as temp:
        fixtures(Path(temp), Path(base))
        tests = Path(__file__).parent
        shutil.copyfile(tests / "lua/scenarios/hud_notifications.lua", Path(temp) / "hud_notifications.lua")
        replacement = tests / "fixtures/view-packs/compact-notices"
        shutil.copytree(replacement, Path(temp) / "notifications-compact")
        invalid = Path(temp) / "notifications-invalid"
        shutil.copytree(replacement, invalid)
        script = invalid / "src/ui/widgets/hud_notifications.lua"
        script.write_text(script.read_text().replace('host.sound("click.wav", 50)', 'host.sound("click.wav", 101)'))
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
