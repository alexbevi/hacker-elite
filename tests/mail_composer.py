# SPDX-License-Identifier: GPL-3.0-or-later
"""Check C++ composer editing, prefill and failure publication."""
import copy
import json
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import write_json
from catalog_selection_fixture import translation_fixture
from desktop import fixtures as desktop_fixtures
from gameplay_pack_fixture import gameplay_pack


def fixtures(root, base):
    desktop_fixtures(root, base)
    cases = [
        ("translation", {"desktop.compose.title": "Courrier e\u0301",
                         "desktop.mail.reply.subject": "Réponse e\u0301",
                         "desktop.mail.reply.body": "Suite\n''{value}''\n\n",
                         "session.mail.welcome.from": "a" * 126 + "e\u0301fin",
                         "session.mail.welcome.subject": "Épreuve e\u0301"}),
        ("bad-title", {"desktop.compose.title": "\U0010ffff"}),
        ("bad-tooltip", {"desktop.compose.title.tooltip": "\U0010ffff"}),
        ("bad-field-tip", {"desktop.compose.field.to.tooltip": "\U0010ffff"}),
        ("bad-scroll-tip", {"desktop.compose.scroll.down": "\U0010ffff"}),
        ("bad-clear-label", {"desktop.compose.file.none": "\U0010ffff"}),
        ("bad-send-title", {"desktop.compose.send.unavailable.title": "\U0010ffff"}),
        ("bad-send-body", {"desktop.compose.send.unavailable.body": "\U0010ffff"}),
        ("bad-prefill-subject", {"desktop.mail.reply.subject": "\U0010ffff"}),
        ("bad-prefill-body", {"desktop.mail.reply.body": "\U0010ffff {value}"}),
        ("bad-prefill-limit", {"desktop.mail.reply.body": "X" * 65528 + "{value}"}),
        ("prefill-long", {"desktop.mail.reply.subject": "x" * 200}),
        ("prefill-empty", {"session.mail.welcome.from": "", "desktop.mail.reply.subject": "",
                           "desktop.mail.reply.body": "{value,select,other {}}"}),
    ]
    original = json.loads((base / "locales/en.json").read_text(encoding="utf-8"))["messages"]
    for name, entries in cases:
        messages = {key: copy.deepcopy(original[key]) for key in entries}
        for key, value in entries.items():
            messages[key]["text"] = value
        directory = root / ('composer-' + name)
        pack, _ = translation_fixture(directory, namespace="org.hackerelite.base", locale="en",
                                       messages=messages, replaces=list(entries))
        pack["requires"].append("messageformat-v1")
        pack["dependencies"]["org.hackerelite.base"] = "0.87.0"
        write_json(directory / "manifest.json", pack)
    directory = root / "composer-nav-after"
    pack = gameplay_pack(directory)
    manifest = json.loads((base / "manifest.json").read_text())
    pack["requires"] = copy.deepcopy(manifest["requires"])
    pack["dependencies"] = {"org.hackerelite.base": "0.87.0"}
    declaration = copy.deepcopy(manifest["behaviors"]["desktop.navigation"])
    declaration["script"] = "scripts/navigation.lua"
    pack["behaviors"] = {"navigation": declaration}
    pack["replacements"] = {"org.hackerelite.base:desktop.navigation": "navigation"}
    source = (base / "scripts/desktop_navigation.lua").read_text().replace(
        'host.open_reply()', 'host.open_reply(); error("discard handoff")')
    (directory / "scripts/navigation.lua").write_text(source, encoding="utf-8")
    write_json(directory / "manifest.json", pack)
    for name, feature in [("feature", "desktop-compose-v1"), ("target", None)]:
        directory = root / ("composer-retired-" + name)
        pack = gameplay_pack(directory)
        pack["dependencies"] = {"org.hackerelite.base": "0.87.0"}
        if feature:
            pack["requires"] += [feature, "messageformat-v1"]
        signatures = {"start": [], "activate": ["string"], "prefill": ["string", "string", "string"],
                      "choose_contact": ["integer"], "choose_file": ["integer"]}
        pack["behaviors"] = {"old.composer": {
            "script": "scripts/composer.lua", "state_schema": None,
            "exports": {name: {"function": name, "arguments": arguments, "result": "nil"}
                        for name, arguments in signatures.items()},
        }}
        pack["replacements"] = {"org.hackerelite.base:desktop.compose": "old.composer"}
        write_json(directory / "manifest.json", pack)
        (directory / "scripts/composer.lua").write_text(
            "return {start=function() end, activate=function() end, prefill=function() end, choose_contact=function() end, choose_file=function() end}", encoding="utf-8")


def app_checks(app, root, data, base):
    profiles = root / "active"
    before = {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.iterdir()}
    preferences = root / "composer-app-preferences"
    preferences.mkdir()
    args = [app, "--smoke-test", "--login", "macos", str(root), data, base,
            "--startup", "login", "--profiles", str(profiles), "--preferences", str(preferences),
            "--fallback", str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf")]
    result = subprocess.run(args, cwd=root, capture_output=True, encoding="utf-8", timeout=40)
    assert result.returncode == 0 and not result.stderr, result.stderr
    for name, expected in [("feature", "desktop.compose"), ("target", "desktop.compose")]:
        result = subprocess.run(args + ["--pack", str(root / ("composer-retired-" + name))],
                                cwd=root, capture_output=True, encoding="utf-8", timeout=40)
        assert result.returncode == 1 and expected in result.stderr, result.stderr
    assert before == {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.iterdir()}
    assert not list(preferences.iterdir())
    print("App login startup/close and retired composer API rejection passed")


if __name__ == "__main__":
    contract, data, base = (str(Path(arg).resolve()) for arg in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite composer ") as directory:
        fixtures(Path(directory), Path(base))
        result = subprocess.run([contract, directory, data, base, str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf")],
                                cwd=directory, capture_output=True, encoding="utf-8", timeout=280, check=False)
        assert "composer-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        print(result.stderr, end="", file=sys.stderr)
        if result.returncode:
            sys.exit(result.returncode)
        if "--app" in sys.argv:
            app_checks(str(Path(sys.argv[sys.argv.index("--app") + 1]).resolve()), Path(directory), data, base)
