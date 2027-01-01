# SPDX-License-Identifier: GPL-3.0-or-later

"""Check Lua gateway layout, slot rendering and Desktop handoff."""

import copy
import json
import shutil
import subprocess
import sys
import tempfile
from login_fixture import assert_returning_agent_preferences, returning_agent_command
from pathlib import Path

from catalog_fixture import replace_text, message, write_json
from catalog_selection_fixture import translation_fixture
from desktop_connection import fixtures as connection_fixtures
from gameplay_pack_fixture import gameplay_pack
from gateway_layout_fixture import layout_images
from tiff_probe import tiff
from view_fixture import view_pack


def fixtures(root, base):
    connection_fixtures(root, base)
    (root / "data").mkdir(exist_ok=True)
    (root / "data/gatewaydefs.txt").write_text(
        "Columns\nnumgateways 2\nUnused\n0 0 0 0 0 1 200 200 Unused\nmodem 0 0\npower 0 0\n"
        "Gateway ALPHA       \n0 4 4 0 2 7 201 201 Test\ncpu 5 5 45 5 85 5 125 5\n"
        "mem 10 65 30 65 50 65 70 65\nsec 100 65 140 65\nmodem 10 120\npower 100 120\n",
        encoding="ascii",
    )
    layout_images(root, 1, 201, 201)
    (root / "small-diagram.tif").write_bytes(tiff(20, 20, 3, bytes([10, 20, 30]) * 400))
    messages = json.loads((base / "locales/en.json").read_text())["messages"]

    for name, entries in [
        ("translation", {"gateway.layout.title": "Réseau e\u0301",
                         "gateway.layout.cpu": "Processeur ({speed,number,::precision-integer group-off})"}),
        ("bad-title", {"gateway.layout.title": "\U0010ffff"}),
        ("bad-tooltip", {"gateway.layout.power": "\U0010ffff"}),
    ]:
        translated = {key: copy.deepcopy(messages[key]) for key in entries}
        for key, value in entries.items():
            translated[key] = replace_text(translated[key], value)
        directory = root / ("layout-" + name)
        model, _ = translation_fixture(directory, namespace="hacker-elite", locale="en",
                                       messages=translated, replaces=list(entries))
        model["requires"].append("messageformat-v1")
        model["dependencies"]["hacker-elite"] = "0.1.0"
        write_json(directory / "manifest.json", model)
    for name, feature in [("feature", "desktop-gateway-layout-v1"), ("target", None)]:
        directory = root / ("layout-retired-" + name)
        model = gameplay_pack(directory)
        model["dependencies"] = {"hacker-elite": "0.1.0"}
        if feature:
            model["requires"].append(feature)
        model["behaviors"] = {"old.layout": {
            "script": "scripts/layout.lua", "state_schema": None,
            "exports": {
                "start": {"function": "start", "arguments": [], "result": "nil"},
                "activate": {"function": "activate", "arguments": ["string"], "result": "nil"},
            },
        }}
        model["replacements"] = {"hacker-elite:desktop.gateway-layout": "old.layout"}
        write_json(directory / "manifest.json", model)
        (directory / "scripts/layout.lua").write_text(
            "return {start=function() return nil end, activate=function() return nil end}", encoding="utf-8")


def reload_fixture(root, tests):
    pack = root / "layout-reload"
    shutil.copytree(tests / "fixtures/view-packs/alternate-layout", pack)
    manifest_file = pack / "manifest.json"
    manifest = json.loads(manifest_file.read_text())
    view = next(iter(manifest["views"].values()))
    script = Path(view["script"])
    replacement = (pack / script).read_text(encoding="utf-8")
    replacement = replacement.replace('  host.tooltip("hacker-elite:gateway.layout.power")',
                                      '  host.integer_arg("speed", host.cpu(1))\n'
                                      '  host.tooltip(host.format("hacker-elite:gateway.layout.cpu"))')
    replacement = replacement.replace('host.text("dismiss", "hacker-elite:desktop.hardware.layout", '
                                      '"button", 280, 320, 170, 20, "return", "")',
                                      'host.shape("dismiss", "button", 965, 52, 13, 13, "return", "")')
    rejected = replacement.replace('host.slot("cpu", 1, "x")', 'host.slot("cpu", 0, "x")')
    for name, source in [("replacement", replacement), ("invalid", rejected)]:
        variant = script.with_name(name + ".lua")
        (pack / variant).write_text(source, encoding="utf-8")
        view["script"] = variant.as_posix()
        write_json(pack / (name + ".json"), manifest)


def artwork_fixture(root, base):
    version = json.loads((base / "manifest.json").read_text())["version"]
    pack = view_pack(root, version, "layout-artwork", "gateway-layout-artwork")
    manifest = json.loads((pack / "manifest.json").read_text())
    for variant, stem in [("replacement", "alternate"), ("invalid", "../alternate"), ("missing", "absent")]:
        script = variant + ".lua"
        (pack / script).write_text(f'''return {{select = function(index, stem)
  assert(index == 0 and stem == "custom")
  return "{stem}"
end}}
''', encoding="utf-8")
        manifest["views"]["window"]["script"] = script
        write_json(pack / (variant + ".json"), manifest)
    shutil.copyfile(pack / "replacement.json", pack / "manifest.json")
    assets = root / "graphics/gateway"
    for stem, rgb in [("custom", (60, 90, 120)), ("alternate", (90, 40, 80))]:
        (assets / (stem + ".tif")).write_bytes(tiff(201, 201, 3, bytes(rgb) * 201 * 201))


def app_checks(app, root, data, base):
    profiles = root / "active"
    before = {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.iterdir()}
    preferences = root / "layout-app-preferences"
    preferences.mkdir()
    args = [app, "--smoke-test", "--login", "macos", str(root), data, base,
            "--profiles", str(profiles), "--preferences", str(preferences),
            "--fallback", str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf")]
    result = subprocess.run(returning_agent_command(args), cwd=root, capture_output=True, text=True, timeout=40)
    assert result.returncode == 0 and not result.stderr, result.stderr
    for name, expected in [("feature", "desktop-gateway-layout-v1"), ("target", "desktop.gateway-layout")]:
        result = subprocess.run(returning_agent_command(args + ["--pack", str(root / ("layout-retired-" + name))]),
                                cwd=root, capture_output=True, text=True, timeout=40)
        assert result.returncode == 1 and expected in result.stderr, result.stderr
    assert before == {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.iterdir()}
    assert_returning_agent_preferences(preferences)
    print("App login startup/close and retired gateway-layout API rejection passed")


if __name__ == "__main__":
    contract, data, base = (str(Path(a).resolve()) for a in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite layout ") as directory:
        root = Path(directory)
        fixtures(root, Path(base))
        tests = Path(__file__).parent.resolve()
        shutil.copyfile(tests / "lua/scenarios/gateway_layout.lua", root / "gateway_layout.lua")
        shutil.copytree(tests / "fixtures/view-packs/alternate-layout", root / "layout-alternate")
        reload_fixture(root, tests)
        artwork_fixture(root, Path(base))
        result = subprocess.run([contract, directory, data, base, str(Path(__file__).parent / "fixtures/calendar-fallback.ttf")],
                                cwd=directory, capture_output=True, text=True, timeout=280, check=False)
        assert "layout-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        print(result.stderr, end="", file=sys.stderr)
        if result.returncode:
            sys.exit(result.returncode)
        if "--app" in sys.argv:
            app_checks(str(Path(sys.argv[sys.argv.index("--app") + 1]).resolve()), root, data, base)
