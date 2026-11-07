# SPDX-License-Identifier: GPL-3.0-or-later
"""Check retained draft editing, input ownership and selected composer actions."""
import copy
import json
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import message, write_json
from catalog_selection_fixture import translation_fixture
from desktop import fixtures as desktop_fixtures
from gameplay_pack_fixture import gameplay_pack


def fixtures(root, base):
    desktop_fixtures(root, base)
    manifest = json.loads((base / "manifest.json").read_text(encoding="utf-8"))
    source = (base / "scripts/desktop_compose.lua").read_text(encoding="utf-8")
    clear = 'host.replace(" ", " ", " ", true)\n            host.attachment_label(prefix .. "file.none")'
    marker = 'host.scroll(prefix .. "scroll.up", prefix .. "scroll.track", prefix .. "scroll.down")'
    cases = {
        "start-after": source.replace(marker, marker + '; error("discard composer")'),
        "start-wrong": source.replace(marker + "\n        return nil", marker + "\n        return true"),
        "start-budget": source.replace(marker, "while true do end"),
        "scope": "local value = host.value('to')\n" + source,
        "feature": source,
        "requires": source,
        "bad-field": source.replace('host.field(key,', 'host.field("invalid",'),
        "clear-after": source.replace(clear, clear + '; error("discard reset")'),
        "clear-wrong": source.replace(clear, clear + '; return true'),
        "clear-budget": source.replace(clear, clear + '; while true do end'),
        "missing-label": source.replace('host.attachment_label(prefix .. "file.none")', ''),
        "suppress": source.replace(clear, '-- Suppress reset.'),
        "prefill-after": source.replace('host.animate("body", body, 1000)', 'host.animate("body", body, 1000); error("discard prefill")'),
        "prefill-wrong": source.replace('host.animate("body", body, 1000)', 'host.animate("body", body, 1000); do return true end'),
        "prefill-budget": source.replace('host.animate("body", body, 1000)', 'host.animate("body", body, 1000); while true do end'),
        "prefill-duration": source.replace('host.animate("body", body, 1000)', 'host.animate("body", body, -1)'),
        "prefill-duplicate": source.replace('host.animate("body", body, 1000)', 'host.animate("body", body, 1000); host.animate("body", body, 1)'),
        "prefill-suppress": source.replace('host.animate("to", to, 1)', '').replace('host.animate("subject", subject, #subject * 50)', '').replace('host.animate("body", body, 1000)', ''),
        "prefill-long": source.replace('subject = host.fit("subject", subject)', 'subject = host.fit("subject", string.rep("x", 200))'),
        "prefill-empty": source.replace('host.animate("to", to, 1)', 'host.animate("to", "", 1)').replace('host.animate("subject", subject, #subject * 50)', 'host.animate("subject", "", 1)').replace('host.animate("body", body, 1000)', 'host.animate("body", "", 1)'),
        "prefill-custom": source.replace('host.animate("to", to, 1)', 'host.animate("to", "custom recipient", 50)').replace('host.animate("subject", subject, #subject * 50)', 'host.animate("subject", "custom subject", 50)').replace('host.animate("body", body, 1000)', 'host.animate("body", "custom body", 50)'),
        "prefill-missing": source,
        "nav-after": source,
        "custom": source.replace('prefix .. key,', 'key == "title" and "org.example.compose:title" or prefix .. key,').replace(clear, 'host.replace("custom", "rules", "body", false)'),
    }
    for name, script in cases.items():
        directory = root / ("composer-" + name)
        model = gameplay_pack(directory)
        model["id"] = "org.example.compose"
        model["dependencies"] = {"org.hackerelite.base": "0.75.0"}
        model["requires"] += ["messageformat-v1", "desktop-compose-v1"]
        if name == "feature":
            model["requires"].remove("desktop-compose-v1")
        if name == "requires":
            model["requires"].remove("messageformat-v1")
        declaration = copy.deepcopy(manifest["behaviors"]["desktop.compose"])
        declaration["script"] = "scripts/flow.lua"
        if name == "prefill-missing":
            del declaration["exports"]["prefill"]
        model["behaviors"] = {"flow": declaration}
        model["replacements"] = {"org.hackerelite.base:desktop.compose": "flow"}
        if name == "nav-after":
            model["requires"] = copy.deepcopy(manifest["requires"])
            navigation = copy.deepcopy(manifest["behaviors"]["desktop.navigation"])
            navigation["script"] = "scripts/navigation.lua"
            model["behaviors"]["navigation"] = navigation
            model["replacements"]["org.hackerelite.base:desktop.navigation"] = "navigation"
            text = (base / "scripts/desktop_navigation.lua").read_text(encoding="utf-8").replace('host.open_reply()', 'host.open_reply(); error("discard handoff")')
            (directory / "scripts/navigation.lua").write_text(text, encoding="utf-8")
        (directory / "scripts/flow.lua").write_text(script, encoding="utf-8")
        write_json(directory / "locales/en.json", {"format_version": 1, "locale": "en", "messages": {"title": message("POST")}})
        write_json(directory / "manifest.json", model)
    directory = root / "composer-translation"
    model, _ = translation_fixture(directory, namespace="org.hackerelite.base", locale="en",
                                   messages={"desktop.compose.title": message("Courrier e\u0301"),
                                             "desktop.mail.reply.subject": message("Réponse e\u0301"),
                                             "desktop.mail.reply.body": {"format": "icu-mf1", "text": "Suite\n''{value}''\n\n", "arguments": {"value": "string"}, "context": "Translated reply opening with the original subject."},
                                             "session.mail.welcome.from": message("a" * 126 + "e\u0301fin"),
                                             "session.mail.welcome.subject": message("Épreuve e\u0301")},
                                   replaces=["desktop.compose.title", "desktop.mail.reply.subject", "desktop.mail.reply.body", "session.mail.welcome.from", "session.mail.welcome.subject"])
    model["requires"].append("messageformat-v1")
    model["dependencies"]["org.hackerelite.base"] = "0.75.0"
    write_json(directory / "manifest.json", model)


if __name__ == "__main__":
    contract, data, base = (str(Path(arg).resolve()) for arg in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite composer ") as directory:
        fixtures(Path(directory), Path(base))
        result = subprocess.run([contract, directory, data, base, str(Path(__file__).parent / "fixtures/calendar-fallback.ttf")],
                                cwd=directory, capture_output=True, text=True, timeout=280, check=False)
        assert "composer-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        print(result.stderr, end="", file=sys.stderr)
        sys.exit(result.returncode)
