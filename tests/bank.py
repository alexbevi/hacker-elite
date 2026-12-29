# SPDX-License-Identifier: GPL-3.0-or-later

"""Check account dial, Lua menu navigation and failed publication."""

import copy
import json
import subprocess
import sys
import tempfile
from login_fixture import assert_returning_agent_preferences, returning_agent_command
from pathlib import Path

from catalog_fixture import replace_text, message, write_json
from catalog_selection_fixture import translation_fixture
from gameplay_pack_fixture import gameplay_pack
from initial_loading import dialler_images
from map_handoff import fixtures as desktop_fixtures
from public_server_menu_fixture import menu_images
from view_fixture import bank_navigation_pack, bank_scenario, view_pack


def fixtures(root, base):
    desktop_fixtures(root, base)
    bank_scenario(root)
    dialler_images(root)
    menu_images(root)
    version = json.loads((base / "manifest.json").read_text())["version"]
    bank_navigation_pack(root, version, "bank-route")
    for mode in ("custom", "invalid"):
        name = "bank-navigation-" + mode
        pack = view_pack(root, version, name, "desktop-navigation-notice", {
            "title": "Account menu stays open",
            "body": "That option is unavailable. Your bank connection is still active.",
        })
        result = '"notice"' if mode == "custom" else '"unexpected"'
        (pack / "layout.lua").write_text(f"""
local function empty() return "" end
local function handle(outcome, context, operation)
    assert(outcome == "bank-page-unavailable" and context == "bank" and operation == "")
    host.notice("{name}:title", "{name}:body")
    return {result}
end
return {{open = empty, compose = empty, handle = handle}}
""", encoding="utf-8")
    originals = json.loads((base / "locales/en.json").read_text())["messages"]
    for name, entries in [
        ("custom", {"title": "Vault: {bank}", "account.label": "My account e\u0301"}),
        ("bad-title", {"title": "\U0010ffff {bank}"}),
        ("bad-label", {"account.label": "\U0010ffff"}),
        ("bad-tooltip", {"account.tooltip": "\U0010ffff"}),
    ]:
        messages = {"desktop.bank.menu." + key: copy.deepcopy(originals["desktop.bank.menu." + key])
                    for key in entries}
        for key, value in entries.items():
            messages["desktop.bank.menu." + key] = replace_text(messages["desktop.bank.menu." + key], value)
        manifest, _ = translation_fixture(root / ("bank-" + name), "org.example.bank",
                                           "hacker-elite", "en", messages, list(messages))
        manifest["requires"].append("messageformat-v1")
        manifest["dependencies"]["hacker-elite"] = "0.1.0"
        write_json(root / ("bank-" + name) / "manifest.json", manifest)
    for name in ["retired-feature", "retired-target"]:
        pack = gameplay_pack(root / ("bank-" + name))
        pack["dependencies"] = {"hacker-elite": "0.1.0"}
        if name == "retired-feature":
            pack["requires"].append("desktop-bank-menu-v1")
        else:
            pack["replacements"] = {"hacker-elite:desktop.bank-menu": "sample.flow"}
        write_json(root / ("bank-" + name) / "manifest.json", pack)


def app_checks(app, root, data, base):
    profiles = root / "active"
    before = {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.iterdir()}
    preferences = root / "bank-app-preferences"
    preferences.mkdir()
    args = [app, "--smoke-test", "--login", "macos", str(root), data, base,
            "--profiles", str(profiles), "--preferences", str(preferences),
            "--fallback", str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf")]
    result = subprocess.run(returning_agent_command(args), cwd=root, capture_output=True, encoding="utf-8", timeout=40)
    assert result.returncode == 0 and not result.stderr, result.stderr
    for name, expected in [("feature", "desktop-bank-menu-v1"), ("target", "desktop.bank-menu")]:
        result = subprocess.run(returning_agent_command(args + ["--pack", str(root / ("bank-retired-" + name))]),
                                cwd=root, capture_output=True, encoding="utf-8", timeout=40)
        assert result.returncode == 1 and expected in result.stderr, result.stderr
    assert before == {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.iterdir()}
    assert_returning_agent_preferences(preferences)
    print("App startup/close and retired bank menu API rejection passed")


if __name__ == "__main__":
    contract, data, base = (str(Path(x).resolve()) for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite bank ") as directory:
        fixtures(Path(directory), Path(base))
        result = subprocess.run(
            [
                contract,
                directory,
                data,
                base,
                str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf"),
            ],
            cwd=directory,
            capture_output=True,
            encoding="utf-8",
            timeout=280,
            check=False,
        )
        assert "bank-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
        if "--app" in sys.argv:
            app_checks(str(Path(sys.argv[sys.argv.index("--app") + 1]).resolve()),
                       Path(directory), data, base)
