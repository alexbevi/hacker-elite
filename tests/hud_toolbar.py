# SPDX-License-Identifier: GPL-3.0-or-later

import json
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
from view_fixture import view_pack


def fixtures(root, base):
    header_fixtures(root, base)
    for name in ["software", "hardware", "memory", "status", "finance", "newmail", "analyser"]:
        size = 53 if name == "software" else 24
        for suffix, color in [
            ("", (220, 0, 0)),
            ("_h", (0, 0, 220)),
            ("_c", (0, 220, 0)),
        ]:
            if name == "analyser":
                color = tuple(channel + 10 for channel in color)
            (root / f"graphics/hud/{name}{suffix}.tif").write_bytes(
                tiff(size, size, 3, bytes(color) * size * size)
            )
    analyser = root / "graphics/analyser"
    analyser.mkdir(exist_ok=True)
    for name, size in [("localhost", 40), ("remotehost", 40), ("secure", 32), ("nonsecure", 32), ("unknown", 32)]:
        image = tiff(size, size, 3, bytes((30, 60, 90)) * size * size)
        for suffix in ("",) if name == "unknown" else ("", "_h", "_c"):
            (analyser / f"{name}{suffix}.tif").write_bytes(image)
    for name, entries, locale in [
        ("french", {"hud.toolbar.hardware.label": "Matériel",
                    "hud.toolbar.hardware.tooltip": "Voir le matériel"}, "fr"),
        ("bad-tip", {"hud.toolbar.send-mail.tooltip": "\U0010ffff"}, "en"),
    ]:
        target = root / ("toolbar-" + name)
        target.mkdir()
        manifest, _, _ = catalog_fixture(target)
        manifest.update({
            "id": "org.example.toolbar-text",
            "requires": ["catalogs-v1", "translations-v1"],
            "default_locale": None,
            "catalogs": {},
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
        target = root / ("toolbar-retired-" + name)
        manifest = gameplay_pack(target)
        manifest["dependencies"] = {"hacker-elite": "0.1.0"}
        if feature:
            manifest["requires"].append("desktop-toolbar-v1")
        manifest["behaviors"] = {"old.toolbar": {
            "script": "scripts/flow.lua", "state_schema": None,
            "exports": {
                "duration": {"function": "duration", "arguments": ["integer"], "result": "integer"},
                "activate": {"function": "activate", "arguments": ["string", "string"], "result": "nil"},
            },
        }}
        manifest["replacements"] = {"hacker-elite:desktop.toolbar": "old.toolbar"}
        write_json(target / "manifest.json", manifest)
        (target / "scripts/flow.lua").write_text(
            "return {duration=function(i) return 200+i*100 end, activate=function() return nil end}",
            encoding="utf-8",
        )


def reload_fixture(root):
    tests = Path(__file__).parent
    shutil.copyfile(tests / "lua/scenarios/hud_toolbar.lua", root / "hud_toolbar.lua")
    pack = root / "toolbar-reload"
    shutil.copytree(tests / "fixtures/view-packs/compact-toolbar", pack)
    active = pack / "manifest.json"
    manifest = json.loads(active.read_text())
    script_path = Path(manifest["views"]["compact-toolbar"]["script"])
    script = pack / script_path
    edited = script.read_text().replace("340 or 300", "340 or 141").replace("height - 30", "height - 42")
    script.write_text(edited)
    rejected = script_path.with_name("rejected.lua")
    (pack / rejected).write_text(edited.replace("370, height - 42", "1024, height - 42"))
    shutil.copyfile(active, pack / "replacement.json")
    manifest["views"]["compact-toolbar"]["script"] = rejected.as_posix()
    write_json(pack / "invalid.json", manifest)
    hidden = view_pack(root, "0.1.0", "toolbar-hidden", "hud-toolbar-upgrades")
    policy = 'local function empty() return "" end\nreturn {open = empty, compose = empty, handle = function() return "selected" end}'
    (hidden / "layout.lua").write_text(policy, encoding="utf-8")
    (pack / "upgrades.lua").write_text(policy, encoding="utf-8")
    manifest = json.loads((pack / "replacement.json").read_text())
    manifest["views"]["upgrades"] = {"script": "upgrades.lua", "replaces": "hacker-elite:hud-toolbar-upgrades"}
    write_json(pack / "hidden.json", manifest)
    manifest = json.loads((pack / "replacement.json").read_text())
    for variant, value in (("analysis-alias", '"Lab Network Analyser"'), ("analysis-invalid", "false")):
        script = variant + ".lua"
        (pack / script).write_text(f"return {{select = function() return {value} end}}", encoding="utf-8")
        manifest["views"]["analysis-requirement"] = {"script": script, "replaces": "hacker-elite:hud-analysis-upgrade"}
        write_json(pack / (variant + ".json"), manifest)

    manifest = json.loads((pack / "replacement.json").read_text())
    manifest["views"]["upgrades"] = {"script": "lab-status.lua", "replaces": "hacker-elite:hud-toolbar-upgrades"}
    (pack / "lab-status.lua").write_text("""
local function empty() return "" end
local function handle()
    local upgrade = host.analysis_upgrade()
    if host.owns_upgrade(upgrade) then
        host.show_part("connection-analysis", upgrade)
        host.show_part("lab-status", upgrade)
    end
    local lan = host.lan_upgrade()
    if host.owns_upgrade(lan) then host.show_part("lan-view", lan) end
    return "selected"
end
return {open = empty, compose = empty, handle = handle}
""", encoding="utf-8")
    write_json(pack / "lab-status.json", manifest)


def app_checks(app, root, data, base):
    profiles = root / "active"
    preferences = root / "toolbar-app-preferences"
    preferences.mkdir()
    before = {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.iterdir()}
    args = [app, "--smoke-test", "--login", "macos", str(root), data, base,
            "--profiles", str(profiles), "--preferences", str(preferences),
            "--fallback", str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf")]
    result = subprocess.run(returning_agent_command(args), cwd=root, capture_output=True, text=True, timeout=40)
    assert result.returncode == 0 and not result.stderr, result.stderr
    for name, expected in [("feature", "desktop-toolbar-v1"), ("target", "desktop.toolbar")]:
        result = subprocess.run(returning_agent_command(args + ["--pack", str(root / ("toolbar-retired-" + name))]),
                                cwd=root, capture_output=True, text=True, timeout=40)
        assert result.returncode == 1 and expected in result.stderr, result.stderr
    assert before == {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.iterdir()}
    assert_returning_agent_preferences(preferences)
    print("App login startup/close and retired toolbar API rejection passed")


if __name__ == "__main__":
    contract, data, base = [str(Path(x).resolve()) for x in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix="hacker élite toolbar ") as temp:
        fixtures(Path(temp), Path(base))
        reload_fixture(Path(temp))
        shutil.copytree(Path(__file__).parent / "fixtures/view-packs/compact-toolbar", Path(temp) / "toolbar-compact")
        invalid = shutil.copytree(Path(temp) / "toolbar-compact", Path(temp) / "toolbar-bad-lan")
        script = invalid / "src/ui/widgets/hud_toolbar.lua"
        script.write_text(script.read_text().replace("370, height - 30", "1024, height - 30"))

        foreign = view_pack(Path(temp), "0.1.0", "unrelated-toolbar", "hud-toolbar")
        manifest = json.loads((foreign / "manifest.json").read_text())
        manifest["requires"].append("desktop-forms-v1")
        manifest["views"]["window"] = {"script": "layout.lua", "desktop_form": True}
        write_json(foreign / "manifest.json", manifest)
        (foreign / "layout.lua").write_text("return {}", encoding="utf-8")
        rejected = shutil.copytree(Path(temp) / "toolbar-compact", Path(temp) / "toolbar-undeclared")
        script = rejected / "src/ui/widgets/hud_toolbar.lua"
        script.write_text(script.read_text().replace("hacker-elite:finance-pane", "unrelated-toolbar:window"))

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
