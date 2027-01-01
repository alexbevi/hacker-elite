# SPDX-License-Identifier: GPL-3.0-or-later

"""Check pack composer editing, prefill and failure publication."""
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
from desktop import fixtures as desktop_fixtures
from gameplay_pack_fixture import gameplay_pack
from view_fixture import reload_fixture, view_pack


def fixtures(root, base):
    desktop_fixtures(root, base)
    reload_fixture(root, "alternate-composer")
    alternate = root / "alternate-composer"
    replacement_path = alternate / "replacement.json"
    replacement = json.loads(replacement_path.read_text(encoding="utf-8"))
    preedit = "src/ui/panes/preedit.lua"
    replacement["views"]["preedit"] = {"script": preedit, "replaces": "hacker-elite:mail-composer-preedit"}
    (alternate / preedit).write_text('''
local function handle(key)
  if key == "Backspace" then return "cancel" end
  return "hold"
end
return {handle = handle}
''', encoding="utf-8")
    commit = "src/ui/panes/commit.lua"
    replacement["views"]["commit"] = {"script": commit, "replaces": "hacker-elite:mail-composer-commit"}
    (alternate / commit).write_text("""
local function accept(field, text)
  return field == "body" or text ~= "`"
end
return {accept = accept}
""", encoding="utf-8")
    stack = "src/ui/panes/picker_stack.lua"
    replacement["views"]["picker-stack"] = {
        "script": stack, "replaces": "hacker-elite:mail-composer-picker-stack",
    }
    (alternate / stack).write_text("""
local function front(previous)
  assert(previous == "files")
  return "contacts"
end
return {handle = front}
""", encoding="utf-8")
    write_json(replacement_path, replacement)
    rejected_stack = copy.deepcopy(replacement)
    rejected_stack["views"]["picker-stack"]["script"] = "src/ui/panes/invalid_picker_stack.lua"
    (alternate / "src/ui/panes/invalid_picker_stack.lua").write_text(
        'return {handle = function() return "body" end}\n', encoding="utf-8")
    write_json(alternate / "invalid-picker-stack.json", rejected_stack)
    rejected_commit = copy.deepcopy(replacement)
    rejected_commit["views"]["commit"]["script"] = "src/ui/panes/invalid_commit.lua"
    (alternate / "src/ui/panes/invalid_commit.lua").write_text("""
return {accept = function(field)
  if field == "subject" then return "invalid" end
  return true
end}
""", encoding="utf-8")
    write_json(alternate / "invalid-commit.json", rejected_commit)
    replacement["views"]["preedit"]["script"] = "src/ui/panes/invalid_preedit.lua"
    (alternate / "src/ui/panes/invalid_preedit.lua").write_text("return {}\n", encoding="utf-8")
    write_json(alternate / "invalid-preedit.json", replacement)
    version = json.loads((base / "manifest.json").read_text(encoding="utf-8"))["version"]
    handoff = view_pack(root, version, "composer-send-handoff", "composer-send-handoff")
    (handoff / "layout.lua").write_text("""local function empty() return "" end
local function handle(messages)
    host.open_notification("message", messages)
    return "notification"
end
return {open = empty, compose = empty, handle = handle}
""", encoding="utf-8")
    compact = Path(__file__).parent / "fixtures/view-packs/compact-toolbar"
    shutil.copytree(compact, root / "composer-compact-toolbar")
    (root / "alternate-composer/src/ui/panes/failed.lua").write_text("""
return {
  open = function() return "draft" end,
  compose = function()
    host.field("to", "partial_recipient", 730, 365, 275, 20, "")
    error("Rejected Send Mail layout")
  end,
  handle = function() return "" end,
}
""")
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
            messages[key] = replace_text(messages[key], value)
        directory = root / ('composer-' + name)
        pack, _ = translation_fixture(directory, namespace="hacker-elite", locale="en",
                                       messages=messages, replaces=list(entries))
        pack["requires"].append("messageformat-v1")
        pack["dependencies"]["hacker-elite"] = "0.1.0"
        write_json(directory / "manifest.json", pack)
    for name, feature in [("feature", "desktop-compose-v1"), ("target", None)]:
        directory = root / ("composer-retired-" + name)
        pack = gameplay_pack(directory)
        pack["dependencies"] = {"hacker-elite": "0.1.0"}
        if feature:
            pack["requires"] += [feature, "messageformat-v1"]
        signatures = {"start": [], "activate": ["string"], "prefill": ["string", "string", "string"],
                      "choose_contact": ["integer"], "choose_file": ["integer"]}
        pack["behaviors"] = {"old.composer": {
            "script": "scripts/composer.lua", "state_schema": None,
            "exports": {name: {"function": name, "arguments": arguments, "result": "nil"}
                        for name, arguments in signatures.items()},
        }}
        pack["replacements"] = {"hacker-elite:desktop.compose": "old.composer"}
        write_json(directory / "manifest.json", pack)
        (directory / "scripts/composer.lua").write_text(
            "return {start=function() end, activate=function() end, prefill=function() end, choose_contact=function() end, choose_file=function() end}", encoding="utf-8")


def app_checks(app, root, data, base):
    profiles = root / "active"
    before = {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.iterdir()}
    preferences = root / "composer-app-preferences"
    preferences.mkdir()
    args = [app, "--smoke-test", "--login", "macos", str(root), data, base,
            "--profiles", str(profiles), "--preferences", str(preferences),
            "--fallback", str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf")]
    result = subprocess.run(returning_agent_command(args), cwd=root, capture_output=True, encoding="utf-8", timeout=40)
    assert result.returncode == 0 and not result.stderr, result.stderr
    for name, expected in [("feature", "desktop-compose-v1"), ("target", "desktop.compose")]:
        result = subprocess.run(returning_agent_command(args + ["--pack", str(root / ("composer-retired-" + name))]),
                                cwd=root, capture_output=True, encoding="utf-8", timeout=40)
        assert result.returncode == 1 and expected in result.stderr, result.stderr
    assert before == {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.iterdir()}
    assert_returning_agent_preferences(preferences)
    print("App login startup/close and retired composer API rejection passed")


if __name__ == "__main__":
    contract, data, base = (str(Path(arg).resolve()) for arg in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite composer ") as directory:
        root = Path(directory)
        fixtures(root, Path(base))
        tests = Path(__file__).resolve().parent
        shutil.copyfile(tests / "lua/scenarios/mail_composer.lua", root / "mail_composer.lua")
        shutil.copytree(tests / "fixtures/view-packs/alternate-composer", root / "composer-alternate")
        result = subprocess.run([contract, directory, data, base, str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf")],
                                cwd=directory, capture_output=True, encoding="utf-8", timeout=280, check=False)
        assert "composer-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        print(result.stderr, end="", file=sys.stderr)
        if result.returncode:
            sys.exit(result.returncode)
        if "--app" in sys.argv:
            app_checks(str(Path(sys.argv[sys.argv.index("--app") + 1]).resolve()), Path(directory), data, base)
