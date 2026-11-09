# SPDX-License-Identifier: GPL-3.0-or-later
"""Check fixed gateway layout, slot rendering and Desktop handoff."""

import copy
import json
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import message, write_json
from catalog_selection_fixture import translation_fixture
from desktop_connection import fixtures as connection_fixtures
from gameplay_pack_fixture import gameplay_pack
from gateway_layout_fixture import layout_images
from tiff_probe import tiff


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
    manifest = json.loads((base / "manifest.json").read_text())
    messages = json.loads((base / "locales/en.json").read_text())["messages"]

    def pack(name, target, declaration, source, features):
        directory = root / ("layout-" + name)
        model = gameplay_pack(directory)
        model["id"] = "org.example.layout"
        model["dependencies"] = {"org.hackerelite.base": "0.88.0"}
        model["requires"] += features
        declaration = copy.deepcopy(declaration)
        declaration["script"] = "scripts/flow.lua"
        model["behaviors"] = {"flow": declaration}
        model["replacements"] = {"org.hackerelite.base:" + target: "flow"}
        (directory / "scripts/flow.lua").write_text(source, encoding="utf-8")
        own = {"notice": message("Synthetic layout")}
        write_json(directory / "locales/en.json", {"format_version": 1, "locale": "en", "messages": own})
        write_json(directory / "manifest.json", model)

    navigation = (base / "scripts/desktop_navigation.lua").read_text()
    for name in ["open-after", "close-after", "nav-feature", "remote"]:
        source = navigation
        if name in {"open-after", "close-after"}:
            operation = 'host.set_layout("open")' if name == "open-after" else 'host.set_layout("closed")'
            source = source.replace(operation, operation + '; error("discard handoff")')
        if name == "remote":
            source = source.replace('if source == "toolbar" and (', 'if source == "toolbar" and action == "status" then present("login")\n        elseif source == "toolbar" and (', 1)
        features = ["desktop-navigation-v1", "desktop-local-v1", "desktop-map-v1"]
        if name != "nav-feature":
            features.append("desktop-layout-v1")
        pack(name, "desktop.navigation", manifest["behaviors"]["desktop.navigation"], source, features)
    for name, entries in [
        ("translation", {"gateway.layout.title": "Réseau e\u0301",
                         "gateway.layout.cpu": "Processeur ({speed,number,::precision-integer group-off})"}),
        ("bad-title", {"gateway.layout.title": "\U0010ffff"}),
        ("bad-tooltip", {"gateway.layout.power": "\U0010ffff"}),
    ]:
        translated = {key: copy.deepcopy(messages[key]) for key in entries}
        for key, value in entries.items():
            translated[key]["text"] = value
        directory = root / ("layout-" + name)
        model, _ = translation_fixture(directory, namespace="org.hackerelite.base", locale="en",
                                       messages=translated, replaces=list(entries))
        model["requires"].append("messageformat-v1")
        model["dependencies"]["org.hackerelite.base"] = "0.88.0"
        write_json(directory / "manifest.json", model)
    for name, feature in [("feature", "desktop-gateway-layout-v1"), ("target", None)]:
        directory = root / ("layout-retired-" + name)
        model = gameplay_pack(directory)
        model["dependencies"] = {"org.hackerelite.base": "0.88.0"}
        if feature:
            model["requires"].append(feature)
        model["behaviors"] = {"old.layout": {
            "script": "scripts/layout.lua", "state_schema": None,
            "exports": {
                "start": {"function": "start", "arguments": [], "result": "nil"},
                "activate": {"function": "activate", "arguments": ["string"], "result": "nil"},
            },
        }}
        model["replacements"] = {"org.hackerelite.base:desktop.gateway-layout": "old.layout"}
        write_json(directory / "manifest.json", model)
        (directory / "scripts/layout.lua").write_text(
            "return {start=function() return nil end, activate=function() return nil end}", encoding="utf-8")


def app_checks(app, root, data, base):
    profiles = root / "active"
    before = {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.iterdir()}
    preferences = root / "layout-app-preferences"
    preferences.mkdir()
    args = [app, "--smoke-test", "--login", "macos", str(root), data, base,
            "--startup", "login", "--profiles", str(profiles), "--preferences", str(preferences),
            "--fallback", str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf")]
    result = subprocess.run(args, cwd=root, capture_output=True, text=True, timeout=40)
    assert result.returncode == 0 and not result.stderr, result.stderr
    for name, expected in [("feature", "desktop-gateway-layout-v1"), ("target", "desktop.gateway-layout")]:
        result = subprocess.run(args + ["--pack", str(root / ("layout-retired-" + name))],
                                cwd=root, capture_output=True, text=True, timeout=40)
        assert result.returncode == 1 and expected in result.stderr, result.stderr
    assert before == {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.iterdir()}
    assert not list(preferences.iterdir())
    print("App login startup/close and retired gateway-layout API rejection passed")


if __name__ == "__main__":
    contract, data, base = (str(Path(a).resolve()) for a in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite layout ") as directory:
        root = Path(directory)
        fixtures(root, Path(base))
        result = subprocess.run([contract, directory, data, base, str(Path(__file__).parent / "fixtures/calendar-fallback.ttf")],
                                cwd=directory, capture_output=True, text=True, timeout=280, check=False)
        assert "layout-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        print(result.stderr, end="", file=sys.stderr)
        if result.returncode:
            sys.exit(result.returncode)
        if "--app" in sys.argv:
            app_checks(str(Path(sys.argv[sys.argv.index("--app") + 1]).resolve()), root, data, base)
