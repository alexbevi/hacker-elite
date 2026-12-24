# SPDX-License-Identifier: GPL-3.0-or-later

"""Check Lua status inspection and local-pane replacement with authored data."""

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
from view_fixture import reload_fixture


def fixtures(root, base):
    connection_fixtures(root, base)
    write_gateway_catalog(root)
    layout_images(root)
    base_messages = json.loads((base / "locales/en.json").read_text())["messages"]
    for name, entries in [
        ("translation", {"desktop.status.title": "Agent e\u0301",
                         "desktop.status.rating.uplink.registered": "Élite e\u0301"}),
        ("bad-title", {"desktop.status.title": "\U0010ffff"}),
        ("bad-tooltip", {"desktop.status.close.tooltip": "\U0010ffff"}),
        ("bad-template", {"desktop.status.uplink": "\U0010ffff {grade} {rating}"}),
        ("bad-rating", {"desktop.status.rating.uplink.registered": "\U0010ffff"}),
        ("bad-legal", {"desktop.status.none": "\U0010ffff"}),
    ]:
        messages = {key: copy.deepcopy(base_messages[key]) for key in entries}
        for key, value in entries.items():
            messages[key] = replace_text(messages[key], value)
        directory = root / ("status-" + name)
        pack, _ = translation_fixture(directory, namespace="hacker-elite", locale="en",
                                       messages=messages, replaces=list(entries))
        pack["requires"].append("messageformat-v1")
        pack["dependencies"]["hacker-elite"] = "0.1.0"
        write_json(directory / "manifest.json", pack)
    for name, feature in [("feature", "desktop-status-v1"), ("target", None)]:
        directory = root / ("status-retired-" + name)
        pack = gameplay_pack(directory)
        pack["dependencies"] = {"hacker-elite": "0.1.0"}
        if feature:
            pack["requires"].append(feature)
        pack["behaviors"] = {"old.status": {
            "script": "scripts/status.lua", "state_schema": None,
            "exports": {
                "start": {"function": "start", "arguments": [], "result": "nil"},
                "activate": {"function": "activate", "arguments": ["string"], "result": "nil"},
            },
        }}
        pack["replacements"] = {"hacker-elite:desktop.status": "old.status"}
        write_json(directory / "manifest.json", pack)
        (directory / "scripts/status.lua").write_text(
            "return {start=function() return nil end, activate=function() return nil end}", encoding="utf-8")


def app_checks(app, root, data, base):
    profiles = root / "active"
    before = {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.iterdir()}
    preferences = root / "status-app-preferences"
    preferences.mkdir()
    args = [app, "--smoke-test", "--login", "macos", str(root), data, base,
            "--profiles", str(profiles), "--preferences", str(preferences),
            "--fallback", str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf")]
    result = subprocess.run(returning_agent_command(args), cwd=root, capture_output=True, text=True, timeout=40)
    assert result.returncode == 0 and not result.stderr, result.stderr
    for name, expected in [("feature", "desktop-status-v1"), ("target", "desktop.status")]:
        result = subprocess.run(returning_agent_command(args + ["--pack", str(root / ("status-retired-" + name))]),
                                cwd=root, capture_output=True, text=True, timeout=40)
        assert result.returncode == 1 and expected in result.stderr, result.stderr
    assert before == {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.iterdir()}
    assert_returning_agent_preferences(preferences)
    print("App login startup/close and retired status API rejection passed")


if __name__ == "__main__":
    contract, data, base = (str(Path(a).resolve()) for a in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite status ") as directory:
        fixtures(Path(directory), Path(base))
        tests = Path(__file__).parent.resolve()
        shutil.copyfile(tests / "lua/scenarios/status.lua", Path(directory) / "status.lua")
        shutil.copytree(tests / "fixtures/view-packs/alternate-status", Path(directory) / "status-alternate")
        reload_fixture(Path(directory), "alternate-status")
        result = subprocess.run(
            [contract, directory, data, base, str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf")],
            cwd=directory, capture_output=True, encoding="utf-8", timeout=280, check=False,
        )
        assert "status-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        print(result.stderr, end="", file=sys.stderr)
        if result.returncode:
            sys.exit(result.returncode)
        if "--app" in sys.argv:
            app_checks(str(Path(sys.argv[sys.argv.index("--app") + 1]).resolve()), Path(directory), data, base)
