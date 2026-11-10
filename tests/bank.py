# SPDX-License-Identifier: GPL-3.0-or-later
"""Check account dial, C++ menu ownership and failed publication."""

import copy
import json
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import message, write_json
from catalog_selection_fixture import translation_fixture
from gameplay_pack_fixture import gameplay_pack
from initial_loading import dialler_images
from map_handoff import fixtures as desktop_fixtures
from public_server_menu_fixture import menu_images


def fixtures(root, base):
    desktop_fixtures(root, base)
    dialler_images(root)
    menu_images(root)
    manifest = json.loads((base / "manifest.json").read_text())
    nav = (base / "scripts/desktop_navigation.lua").read_text()
    sources = {
        "dial-error": nav.replace(
            "host.dial_account()", 'host.dial_account(); error("discard dial")'
        ),
        "connect-error": nav.replace(
            'host.connect_account("menu")',
            'host.connect_account("menu"); error("discard connection")',
        ),
        "wrong-mode": nav.replace(
            'host.connect_account("menu")', 'host.connect_link("about")'
        ),
        "suppress": nav.replace("host.dial_account()", "local ignored=true"),
        "feature": nav,
        "requires": nav,
    }
    originals = json.loads((base / "locales/en.json").read_text())["messages"]
    for name, source in sources.items():
        target = "desktop.navigation"
        folder = root / ("bank-" + name)
        m = gameplay_pack(folder)
        m["id"] = "org.example.bank"
        m["dependencies"] = {"org.hackerelite.base": "0.89.0"}
        m["requires"] += [
            "desktop-navigation-v1", "desktop-map-v1", "desktop-connection-v1",
            "desktop-local-v1", "desktop-quick-link-v1", "desktop-bank-pages-v1",
        ]
        if name == "feature":
            m["requires"].remove("desktop-bank-pages-v1")
        else:
            m["requires"].append("desktop-account-v1")
        if name == "requires":
            m["requires"].remove("desktop-connection-v1")
            m["requires"].remove("desktop-quick-link-v1")
        declaration = copy.deepcopy(manifest["behaviors"][target])
        declaration["script"] = "scripts/flow.lua"
        m["behaviors"] = {"flow": declaration}
        m["replacements"] = {"org.hackerelite.base:" + target: "flow"}
        values = {"title": message("Notice"), "body": message("Custom bank")}
        write_json(folder / "manifest.json", m)
        write_json(
            folder / "locales/en.json",
            {"format_version": 1, "locale": "en", "messages": values},
        )
        (folder / "scripts/flow.lua").write_text(source, encoding="utf-8")

    for name, entries in [
        ("custom", {"title": "Vault: {bank}", "account.label": "My account e\u0301"}),
        ("bad-title", {"title": "\U0010ffff {bank}"}),
        ("bad-label", {"account.label": "\U0010ffff"}),
        ("bad-tooltip", {"account.tooltip": "\U0010ffff"}),
    ]:
        messages = {"desktop.bank.menu." + key: copy.deepcopy(originals["desktop.bank.menu." + key])
                    for key in entries}
        for key, value in entries.items():
            messages["desktop.bank.menu." + key]["text"] = value
        manifest, _ = translation_fixture(root / ("bank-" + name), "org.example.bank",
                                           "org.hackerelite.base", "en", messages, list(messages))
        manifest["requires"].append("messageformat-v1")
        manifest["dependencies"]["org.hackerelite.base"] = "0.89.0"
        write_json(root / ("bank-" + name) / "manifest.json", manifest)
    for name in ["retired-feature", "retired-target"]:
        pack = gameplay_pack(root / ("bank-" + name))
        pack["dependencies"] = {"org.hackerelite.base": "0.89.0"}
        if name == "retired-feature":
            pack["requires"].append("desktop-bank-menu-v1")
        else:
            pack["replacements"] = {"org.hackerelite.base:desktop.bank-menu": "sample.flow"}
        write_json(root / ("bank-" + name) / "manifest.json", pack)


def app_checks(app, root, data, base):
    profiles = root / "active"
    before = {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.iterdir()}
    preferences = root / "bank-app-preferences"
    preferences.mkdir()
    args = [app, "--smoke-test", "--login", "macos", str(root), data, base,
            "--startup", "login", "--profiles", str(profiles), "--preferences", str(preferences),
            "--fallback", str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf")]
    result = subprocess.run(args, cwd=root, capture_output=True, encoding="utf-8", timeout=40)
    assert result.returncode == 0 and not result.stderr, result.stderr
    for name, expected in [("feature", "desktop-bank-menu-v1"), ("target", "desktop.bank-menu")]:
        result = subprocess.run(args + ["--pack", str(root / ("bank-retired-" + name))],
                                cwd=root, capture_output=True, encoding="utf-8", timeout=40)
        assert result.returncode == 1 and expected in result.stderr, result.stderr
    assert before == {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.iterdir()}
    assert not list(preferences.iterdir())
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
