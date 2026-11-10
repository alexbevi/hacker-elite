# SPDX-License-Identifier: GPL-3.0-or-later
"""Check C++ finance presentation, polling and failure publication."""
import copy
import json
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import write_json
from catalog_selection_fixture import translation_fixture
from desktop_connection import fixtures as connection_fixtures
from gameplay_pack_fixture import gameplay_pack


def fixtures(root, base):
    connection_fixtures(root, base)
    manifest = json.loads((base / "manifest.json").read_text())
    original = json.loads((base / "locales/en.json").read_text(encoding="utf-8"))["messages"]
    cases = [
        ("translation", {"desktop.finance.title": "Compte e\u0301",
                         "desktop.finance.total": "Disponible {balance,number,::precision-integer group-off}"}),
        ("bad-title", {"desktop.finance.title": "\U0010ffff"}),
        ("bad-close-tip", {"desktop.finance.close.tooltip": "\U0010ffff"}),
        ("bad-account-tip", {"desktop.finance.account.tooltip": "\U0010ffff"}),
        ("bad-heading", {"desktop.finance.heading.bank": "\U0010ffff"}),
        ("bad-loading", {"desktop.finance.loading": "\U0010ffff"}),
        ("bad-total", {"desktop.finance.total": "\U0010ffff {balance}"}),
        ("bad-number", {"desktop.finance.account.number": "\U0010ffff {number}"}),
        ("bad-bank", {"desktop.finance.account.bank": "\U0010ffff {bank}"}),
        ("bad-balance", {"desktop.finance.account.balance": "\U0010ffff {balance}"}),
        ("bad-positive", {"desktop.finance.delta.positive": "\U0010ffff {change}"}),
        ("bad-negative", {"desktop.finance.delta.negative": "\U0010ffff {change}"}),
    ]
    for name, entries in cases:
        messages = {key: copy.deepcopy(original[key]) for key in entries}
        for key, value in entries.items():
            messages[key]["text"] = value
        directory = root / ("finance-" + name)
        pack, _ = translation_fixture(directory, namespace="org.hackerelite.base", locale="en",
                                       messages=messages, replaces=list(entries))
        pack["requires"].append("messageformat-v1")
        pack["dependencies"]["org.hackerelite.base"] = "0.89.0"
        write_json(directory / "manifest.json", pack)
    for name, feature in [("feature", "desktop-finance-v1"), ("target", None)]:
        directory = root / ("finance-retired-" + name)
        pack = gameplay_pack(directory)
        pack["dependencies"] = {"org.hackerelite.base": "0.89.0"}
        if feature:
            pack["requires"] += [feature, "messageformat-v1"]
        pack["behaviors"] = {"old.finance": {
            "script": "scripts/finance.lua", "state_schema": None,
            "exports": {name: {"function": name, "arguments": arguments, "result": "nil"}
                        for name, arguments in {"start": [], "advance": ["integer"], "activate": ["string"]}.items()},
        }}
        pack["replacements"] = {"org.hackerelite.base:desktop.finance": "old.finance"}
        write_json(directory / "manifest.json", pack)
        (directory / "scripts/finance.lua").write_text(
            "return {start=function() end,advance=function(now) end,activate=function(action) end}", encoding="utf-8")
    nav = (base / "scripts/desktop_navigation.lua").read_text()
    for name in (
        "local-silent",
        "local-after",
        "local-feature",
        "local-requires",
        "close-after",
    ):
        directory = root / ("finance-" + name)
        m = gameplay_pack(directory)
        m["id"] = "org.example.finance"
        m["dependencies"] = {"org.hackerelite.base": "0.89.0"}
        m["requires"] += ["desktop-navigation-v1", "desktop-map-v1"]
        if name != "local-feature":
            m["requires"].append("desktop-local-v1")
        if name == "local-requires":
            m["requires"].remove("desktop-navigation-v1")
            m["requires"].remove("desktop-map-v1")
        declaration = copy.deepcopy(manifest["behaviors"]["desktop.navigation"])
        declaration["script"] = "scripts/flow.lua"
        m["behaviors"] = {"flow": declaration}
        m["replacements"] = {"org.hackerelite.base:desktop.navigation": "flow"}
        source = nav.replace(
            "host.set_local(action)",
            "if false then host.set_local(action) end"
            if name == "local-silent"
            else 'host.set_local(action); error("discard local")'
            if name == "local-after"
            else "host.set_local(action)",
        )
        if name == "close-after":
            source = source.replace(
                'host.set_local("none")',
                'host.set_local("none"); host.play_sound("sounds/close.wav", 0.25); error("discard close")',
            )
        (directory / "scripts/flow.lua").write_text(source, encoding="utf-8")
        write_json(directory / "manifest.json", m)



def app_checks(app, root, data, base):
    profiles = root / "active"
    before = {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.iterdir()}
    preferences = root / "finance-app-preferences"
    preferences.mkdir()
    args = [app, "--smoke-test", "--login", "macos", str(root), data, base,
            "--startup", "login", "--profiles", str(profiles), "--preferences", str(preferences),
            "--fallback", str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf")]
    result = subprocess.run(args, cwd=root, capture_output=True, encoding="utf-8", timeout=40)
    assert result.returncode == 0 and not result.stderr, result.stderr
    for name, expected in [("feature", "desktop-finance-v1"), ("target", "desktop.finance")]:
        result = subprocess.run(args + ["--pack", str(root / ("finance-retired-" + name))],
                                cwd=root, capture_output=True, encoding="utf-8", timeout=40)
        assert result.returncode == 1 and expected in result.stderr, result.stderr
    assert before == {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.iterdir()}
    assert not list(preferences.iterdir())
    print("App login startup/close and retired finance API rejection passed")


if __name__ == "__main__":
    contract, data, base = (str(Path(a).resolve()) for a in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite finance ") as directory:
        fixtures(Path(directory), Path(base))
        result = subprocess.run(
            [contract, directory, data, base, str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf")],
            cwd=directory, capture_output=True, encoding="utf-8", timeout=280, check=False)
        assert "finance-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        print(result.stderr, end="", file=sys.stderr)
        if result.returncode:
            sys.exit(result.returncode)
        if "--app" in sys.argv:
            app_checks(str(Path(sys.argv[sys.argv.index("--app") + 1]).resolve()), Path(directory), data, base)
