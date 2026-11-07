# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise mail identity, scrolling and selected providers with authored data."""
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
    manifest = json.loads((base / "manifest.json").read_text())
    original = (base / "scripts/desktop_mail.lua").read_text()
    cases = {
        "start-after": original.replace('host.body(prefix .. "body", body)', 'host.body(prefix .. "body", body); error("discard body")'),
        "start-wrong": original.replace('host.body(prefix .. "body", body)\n        return nil', 'host.body(prefix .. "body", body)\n        return true'),
        "start-budget": original.replace('host.body(prefix .. "body", body)', 'while true do end'),
        "scope": "local value = host.value('body')\n" + original,
        "bad-index": original.replace('host.value("body")', 'host.address("codes", 999)'),
        "long-body": original.replace('host.body(prefix .. "body", body)', 'local lines = {}; for i = 1, 100 do lines[i] = tostring(i) end; host.body(prefix .. "body", table.concat(lines, "\\n"))'),
        "feature": original,
        "requires": original,
        "delete-after": original.replace('host.erase()', 'host.erase(); error("discard deletion")'),
        "delete-wrong": original.replace('host.erase()', 'host.erase(); return true'),
        "delete-budget": original.replace('host.erase()', 'host.erase(); while true do end'),
        "poll-after": original.replace('if not current then host.close() end', 'if not current then host.close(); error("discard poll") end'),
        "reply-after": original.replace('host.reply(host.value("sender"), host.text(prefix .. "reply.subject"), format("reply.body", host.value("subject")))', 'host.reply("to", "subject", "body"); error("discard reply")'),
        "reply-wrong": original.replace('host.reply(host.value("sender"), host.text(prefix .. "reply.subject"), format("reply.body", host.value("subject")))', 'host.reply("to", "subject", "body"); return true'),
        "reply-budget": original.replace('host.reply(host.value("sender"), host.text(prefix .. "reply.subject"), format("reply.body", host.value("subject")))', 'host.reply("to", "subject", "body"); while true do end'),
        "reply-conflict": original.replace('host.reply(host.value("sender"), host.text(prefix .. "reply.subject"), format("reply.body", host.value("subject")))', 'host.reply("to", "subject", "body"); host.erase()'),
        "reply-suppress": original.replace('host.reply(host.value("sender"), host.text(prefix .. "reply.subject"), format("reply.body", host.value("subject")))', '-- No reply effect.\n'),
        "suppress": original.replace('host.erase()', '-- Suppress deletion.\n'),
        "custom": original.replace('prefix .. "title",', '"org.example.mail:title",').replace('host.erase()', 'host.close()').replace('local body = host.value("body")', 'local body = name("missing")'),
    }
    for name, source in cases.items():
        directory = root / ("mail-" + name)
        model = gameplay_pack(directory)
        model["id"] = "org.example.mail"
        model["dependencies"] = {"org.hackerelite.base": "0.61.0"}
        model["requires"] += ["messageformat-v1", "desktop-mail-v1"]
        if name == "feature":
            model["requires"].remove("desktop-mail-v1")
        if name == "requires":
            model["requires"].remove("messageformat-v1")
        declaration = copy.deepcopy(manifest["behaviors"]["desktop.mail"])
        declaration["script"] = "scripts/flow.lua"
        model["behaviors"] = {"flow": declaration}
        model["replacements"] = {"org.hackerelite.base:desktop.mail": "flow"}
        (directory / "scripts/flow.lua").write_text(source)
        write_json(directory / "locales/en.json", {"format_version": 1, "locale": "en", "messages": {"title": message("COURRIER")}})
        write_json(directory / "manifest.json", model)
    directory = root / "mail-translation"
    texts = {"desktop.mail.title": message("Courrier e\u0301"),
             "session.mail.welcome.from": message("Émetteur e\u0301"),
             "session.mail.welcome.body": message("Ligne e\u0301\n" * 60)}
    model, _ = translation_fixture(directory, namespace="org.hackerelite.base", locale="en",
                                   messages=texts, replaces=list(texts))
    model["dependencies"]["org.hackerelite.base"] = "0.61.0"
    write_json(directory / "manifest.json", model)


if __name__ == "__main__":
    contract, data, base = (str(Path(arg).resolve()) for arg in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite mail ") as directory:
        fixtures(Path(directory), Path(base))
        result = subprocess.run([contract, directory, data, base, str(Path(__file__).parent / "fixtures/calendar-fallback.ttf")],
                                cwd=directory, capture_output=True, text=True, timeout=280, check=False)
        assert "mail-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        print(result.stderr, end="", file=sys.stderr)
        sys.exit(result.returncode)
