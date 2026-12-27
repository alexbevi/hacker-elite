# SPDX-License-Identifier: GPL-3.0-or-later

"""Check Lua hardware inspection and local-pane replacement with authored data."""

import copy
import json
import shutil
import subprocess
import sys
import tempfile
from login_fixture import assert_returning_agent_preferences, returning_agent_command
from pathlib import Path

from catalog_fixture import replace_text, write_json
from catalog_selection_fixture import translation_fixture
from desktop_connection import fixtures as connection_fixtures
from gameplay_pack_fixture import gameplay_pack
from gateway_fixture import write_gateway_catalog
from gateway_layout_fixture import layout_images


def fixtures(root, base):
    connection_fixtures(root, base)
    write_gateway_catalog(root)
    layout_images(root)
    base_messages = json.loads((base / "locales/en.json").read_text())["messages"]
    for name, entries in [
        ("translation", {"desktop.hardware.title": "Réseau", "desktop.hardware.cpu": "CPU e\u0301 {speed,number,::precision-integer group-off}",
                         "desktop.hardware.none": "Aucun"}),
        ("bad-title", {"desktop.hardware.title": "\U0010ffff"}),
        ("bad-tooltip", {"desktop.hardware.layout.tooltip": "\U0010ffff"}),
        ("bad-stat", {"desktop.hardware.cpu": "\U0010ffff {speed,number,::precision-integer group-off}"}),
        ("bad-list", {"desktop.hardware.devices": "\U0010ffff {items}"}),
    ]:
        messages = {key: copy.deepcopy(base_messages[key]) for key in entries}
        for key, value in entries.items():
            messages[key] = replace_text(messages[key], value)
        directory = root / ("hardware-" + name)
        pack, _ = translation_fixture(directory, namespace="hacker-elite", locale="en",
                                       messages=messages, replaces=list(entries))
        pack["requires"].append("messageformat-v1")
        pack["dependencies"]["hacker-elite"] = "0.1.0"
        write_json(directory / "manifest.json", pack)
    for name, feature in [("feature", "desktop-hardware-v1"), ("target", None)]:
        directory = root / ("hardware-retired-" + name)
        pack = gameplay_pack(directory)
        pack["dependencies"] = {"hacker-elite": "0.1.0"}
        if feature:
            pack["requires"].append(feature)
        pack["behaviors"] = {"old.hardware": {
            "script": "scripts/hardware.lua", "state_schema": None,
            "exports": {
                "start": {"function": "start", "arguments": [], "result": "nil"},
                "activate": {"function": "activate", "arguments": ["string"], "result": "nil"},
            },
        }}
        pack["replacements"] = {"hacker-elite:desktop.hardware": "old.hardware"}
        write_json(directory / "manifest.json", pack)
        (directory / "scripts/hardware.lua").write_text(
            "return {start=function() return nil end, activate=function() return nil end}", encoding="utf-8")


def reload_fixture(root):
    pack = root / "hardware-reload"
    shutil.copytree(root / "hardware-alternate", pack)
    manifest_file = pack / "manifest.json"
    manifest = json.loads(manifest_file.read_text())
    view = manifest["views"]["alternate-hardware"]
    script = Path(view["script"])
    replacement = (pack / script).read_text(encoding="utf-8").replace(
        "735, 245, 250, 20", "728, 649, 289, 15"
    )
    invalid = replacement.replace('host.number(0, "modem")', 'host.cpu(0)')
    for name, source in (("replacement", replacement), ("invalid", invalid)):
        variant = script.with_name(name + ".lua")
        (pack / variant).write_text(source, encoding="utf-8")
        view["script"] = variant.as_posix()
        write_json(pack / (name + ".json"), manifest)
    view["script"] = script.as_posix()
    wrong_source = script.with_name("wrong-source.lua")
    (pack / wrong_source).write_text("""return {
    open = function(operation)
        assert(operation == "pane.hardware")
        host.snapshot("agent-status")
        return "hacker-elite:hardware-pane"
    end,
    compose = function() return "none" end,
    handle = function() return "" end,
}
""", encoding="utf-8")
    manifest["views"]["entry"] = {"script": wrong_source.as_posix(), "replaces": "hacker-elite:entry"}
    write_json(pack / "wrong-source.json", manifest)
    del manifest["views"]["entry"]
    del view["replaces"]
    write_json(manifest_file, manifest)


def app_checks(app, root, data, base):
    profiles = root / "active"
    before = {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.iterdir()}
    preferences = root / "hardware-app-preferences"
    preferences.mkdir()
    args = [app, "--smoke-test", "--login", "macos", str(root), data, base,
            "--profiles", str(profiles), "--preferences", str(preferences),
            "--fallback", str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf")]
    result = subprocess.run(returning_agent_command(args), cwd=root, capture_output=True, text=True, timeout=40)
    assert result.returncode == 0 and not result.stderr, result.stderr
    for name, expected in [("feature", "desktop-hardware-v1"), ("target", "desktop.hardware")]:
        result = subprocess.run(returning_agent_command(args + ["--pack", str(root / ("hardware-retired-" + name))]),
                                cwd=root, capture_output=True, text=True, timeout=40)
        assert result.returncode == 1 and expected in result.stderr, result.stderr
    assert before == {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.iterdir()}
    assert_returning_agent_preferences(preferences)
    print("App login startup/close and retired hardware API rejection passed")


if __name__ == "__main__":
    contract, data, base = (str(Path(a).resolve()) for a in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite hardware ") as directory:
        fixtures(Path(directory), Path(base))
        tests = Path(__file__).parent.resolve()
        shutil.copyfile(tests / "lua/scenarios/hardware.lua", Path(directory) / "hardware.lua")
        shutil.copytree(tests / "fixtures/view-packs/alternate-hardware", Path(directory) / "hardware-alternate")
        reload_fixture(Path(directory))
        result = subprocess.run(
            [contract, directory, data, base, str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf")],
            cwd=directory, capture_output=True, encoding="utf-8", timeout=280, check=False,
        )
        assert "hardware-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        print(result.stderr, end="", file=sys.stderr)
        if result.returncode:
            sys.exit(result.returncode)
        if "--app" in sys.argv:
            app_checks(str(Path(sys.argv[sys.argv.index("--app") + 1]).resolve()), Path(directory), data, base)
