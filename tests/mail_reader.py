# SPDX-License-Identifier: GPL-3.0-or-later

"""Check pack mail presentation, captured identity and reply handoff."""

import copy
import json
import shutil
import subprocess
import sys
import tempfile
from login_fixture import assert_returning_agent_preferences, returning_agent_command
from pathlib import Path

from catalog_fixture import message, replace_text, write_json
from catalog_selection_fixture import translation_fixture
from desktop import fixtures as desktop_fixtures
from gameplay_pack_fixture import gameplay_pack
from view_fixture import reload_fixture


def event_notice_pack(root, base, variant, body_key, after_notice="", *, view_action=False):
    folder = root / f"mail-{variant}"
    pack = gameplay_pack(folder)
    pack["id"] = "notice-fixture"
    pack["dependencies"] = {"hacker-elite": json.loads((base / "manifest.json").read_text())["version"]}
    entry = "run" if view_action else "seed"
    target = "actions.request" if view_action else "opening-events"
    pack["requires"].append("pack-event-notice-v1")
    if view_action:
        pack["requires"] += ["views-v1", "desktop-forms-v1", "pack-session-actions-v1"]
        pack["views"] = {
            "launcher": {"script": "scripts/launcher.lua", "replaces": "hacker-elite:gateway-login"},
            "survey": {"script": "scripts/survey.lua", "desktop_form": True},
        }
    else:
        pack["requires"].append("pack-opening-events-v1")
    pack["behaviors"] = {
        target: {
            "script": "scripts/flow.lua",
            "state_schema": None,
            "exports": {entry: {"function": entry, "arguments": ["integer"], "result": "nil"}},
        },
        "events.notice": {
            "script": "scripts/notice.lua",
            "state_schema": None,
            "exports": {
                "accepts": {"function": "accepts", "arguments": ["string"], "result": "boolean"},
                "dispatch": {"function": "dispatch", "arguments": ["string", "integer", "integer"], "result": "nil"},
            },
        },
    }
    write_json(folder / "manifest.json", pack)
    write_json(folder / "locales/en.json", {
        "format_version": 1, "locale": "en",
        "messages": {
            "notice.from": message("Survey desk"),
            "notice.subject": message("Survey reminder"),
            "notice.body": message("The new survey is ready."),
            "survey.request": message("Request survey"),
            "survey.open": message("Open survey desk"),
            "survey.unregistered": message("Open an unregistered form"),
        },
    })
    (folder / "scripts/flow.lua").write_text(f"""
        return {{{entry} = function(now)
          host.schedule("notice", "", now + 60)
          return nil
        end}}
    """, encoding="utf-8")
    (folder / "scripts/notice.lua").write_text(f"""
        return {{
          accepts = function(payload) return payload == "" end,
          dispatch = function(_, deadline, now)
            assert(now > deadline)
            host.deliver_notice("notice-fixture:notice.from", "notice-fixture:notice.subject", "{body_key}")
            {after_notice}
            return nil
          end
        }}
    """, encoding="utf-8")
    if view_action:
        (folder / "scripts/launcher.lua").write_text("""
            local function compose()
              host.text("open_survey", "notice-fixture:survey.open", "button", 170, 200, 180, 24, "survey", "")
              host.text("open_unregistered", "notice-fixture:survey.unregistered", "button", 170, 230, 180, 24,
                  "launcher", "")
              return "form"
            end
            local function handle(state, action)
              host.command("pack.form.open", action)
              return state
            end
            return { open = function() return "launcher" end, compose = compose, handle = handle }
        """, encoding="utf-8")
        (folder / "scripts/survey.lua").write_text("""
            local function compose()
              host.text("request_survey", "notice-fixture:survey.request", "button", 170, 200, 180, 24, "request", "")
              host.text("foreign_request", "notice-fixture:survey.request", "button", 170, 230, 180, 24, "foreign", "")
              return "form"
            end
            local function handle(state, action)
              if action == "request" then host.command("pack.action", action) end
              if action == "foreign" then host.command("pack.action", "hacker-elite:request") end
              if action == "Escape" then host.command("pack.form.back", "") end
              return state
            end
            return { open = function() return "survey" end, compose = compose, handle = handle }
        """, encoding="utf-8")


def fixtures(root, base):
    desktop_fixtures(root, base)
    event_notice_pack(root, base, "event-notice", "notice-fixture:notice.body")
    event_notice_pack(root, base, "event-notice-error", "notice-fixture:notice.body",
                      'host.reschedule(deadline + 180); error("discard notice and successor")')
    event_notice_pack(root, base, "event-notice-foreign", "undeclared:notice.body")
    event_notice_pack(root, base, "event-action", "notice-fixture:notice.body", view_action=True)
    unregistered = shutil.copytree(root / "mail-event-action", root / "unregistered-action")
    manifest = json.loads((unregistered / "manifest.json").read_text())
    manifest["requires"].remove("desktop-forms-v1")
    del manifest["views"]["survey"]["desktop_form"]
    write_json(unregistered / "manifest.json", manifest)
    reload_fixture(root, "alternate-mail")
    pack = root / "alternate-mail"
    manifest_path = pack / "replacement.json"
    manifest = json.loads(manifest_path.read_text())
    manifest["views"]["notice-strip"] = {
        "script": "src/notice_strip.lua",
        "replaces": "hacker-elite:hud-notifications",
    }
    write_json(manifest_path, manifest)
    (pack / "src/notice_strip.lua").write_text("""
return {
  open = function() return "strip" end,
  compose = function(_, _, height)
    for _, kind in ipairs({"message", "mission"}) do
      host.image("reload-" .. kind .. " ", "hud/email.tif", "hud/email_h.tif", "hud/email_c.tif",
        40, height - 41, 24, 24, 100, kind, "hacker-elite:hud.notification.message.tooltip")
      host.flow(500, 30, 200, 100, "")
      host.sound("newmail.wav", 25)
    end
    return "form"
  end,
  handle = function(state, action, selected)
    host.command(selected and "close" or "open", "")
    return state
  end,
}
""")
    invalid = json.loads((pack / "invalid.json").read_text())
    invalid["views"]["notice-strip"] = {**manifest["views"]["notice-strip"], "script": "src/bad_strip.lua"}
    write_json(pack / "invalid.json", invalid)
    (pack / "src/bad_strip.lua").write_text("""
return {
  open = function() return "strip" end,
  compose = function() error("Rejected notification strip") end,
  handle = function() return "" end,
}
""")
    original = json.loads((base / "locales/en.json").read_text())["messages"]
    cases = [
        ("long-body", {"session.mail.welcome.body": "\n".join(str(i) for i in range(1, 101))}),
        ("translation", {"desktop.mail.title": "Courrier e\u0301",
                         "session.mail.welcome.from": "Émetteur e\u0301",
                         "session.mail.welcome.body": "Ligne e\u0301\n" * 60}),
        ("bad-title", {"desktop.mail.title": "\U0010ffff"}),
        ("bad-tooltip", {"desktop.mail.title.tooltip": "\U0010ffff"}),
        ("bad-scroll-tip", {"desktop.mail.scroll.down": "\U0010ffff"}),
        ("bad-header", {"desktop.mail.sender": "\U0010ffff {value}"}),
        ("bad-date", {"desktop.mail.date": "\U0010ffff {value}"}),
        ("bad-subject", {"desktop.mail.subject": "\U0010ffff {value}"}),
        ("bad-body", {"desktop.mail.body": "\U0010ffff {value}"}),
        ("bad-body-limit", {"desktop.mail.body": "X" * 65528 + "{value}"}),
        ("bad-reply-limit", {"desktop.mail.reply.body": "X" * 65528 + "{value}"}),
        ("bad-reply-glyph", {"desktop.mail.reply.subject": "\U0010ffff"}),
    ]
    for name, entries in cases:
        messages = {key: copy.deepcopy(original[key]) for key in entries}
        for key, value in entries.items():
            messages[key] = replace_text(messages[key], value)
        directory = root / ("mail-" + name)
        pack, _ = translation_fixture(directory, namespace="hacker-elite", locale="en",
                                       messages=messages, replaces=list(entries))
        pack["requires"].append("messageformat-v1")
        pack["dependencies"]["hacker-elite"] = "0.1.0"
        write_json(directory / "manifest.json", pack)
    for name, feature in [("feature", "desktop-mail-v1"), ("target", None)]:
        directory = root / ("mail-retired-" + name)
        pack = gameplay_pack(directory)
        pack["dependencies"] = {"hacker-elite": "0.1.0"}
        if feature:
            pack["requires"] += [feature, "messageformat-v1"]
        signatures = {"start": [], "activate": ["string", "boolean"], "poll": ["integer", "boolean"]}
        pack["behaviors"] = {"old.mail": {
            "script": "scripts/mail.lua", "state_schema": None,
            "exports": {name: {"function": name, "arguments": arguments, "result": "nil"}
                        for name, arguments in signatures.items()},
        }}
        pack["replacements"] = {"hacker-elite:desktop.mail": "old.mail"}
        write_json(directory / "manifest.json", pack)
        (directory / "scripts/mail.lua").write_text(
            "return {start=function() end, activate=function() end, poll=function() end}", encoding="utf-8")


def app_checks(app, root, data, base):
    profiles = root / "active"
    before = {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.iterdir()}
    preferences = root / "mail-app-preferences"
    preferences.mkdir()
    args = [app, "--smoke-test", "--login", "macos", str(root), data, base,
            "--profiles", str(profiles), "--preferences", str(preferences),
            "--fallback", str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf")]
    result = subprocess.run(returning_agent_command(args), cwd=root, capture_output=True, text=True, timeout=40)
    assert result.returncode == 0 and not result.stderr, result.stderr
    for name, expected in [("feature", "desktop-mail-v1"), ("target", "desktop.mail")]:
        result = subprocess.run(returning_agent_command(args + ["--pack", str(root / ("mail-retired-" + name))]),
                                cwd=root, capture_output=True, text=True, timeout=40)
        assert result.returncode == 1 and expected in result.stderr, result.stderr
    assert before == {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.iterdir()}
    assert_returning_agent_preferences(preferences)
    print("App login startup/close and retired mail API rejection passed")


if __name__ == "__main__":
    contract, data, base = (str(Path(a).resolve()) for a in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite mail ") as directory:
        root = Path(directory)
        fixtures(root, Path(base))
        tests = Path(__file__).resolve().parent
        shutil.copyfile(tests / "lua/scenarios/mail_reader.lua", root / "mail_reader.lua")
        shutil.copytree(tests / "fixtures/view-packs/alternate-mail", root / "mail-alternate")
        result = subprocess.run(
            [contract, directory, data, base, str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf")],
            cwd=directory, capture_output=True, encoding="utf-8", timeout=280, check=False,
        )
        assert "mail-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        print(result.stderr, end="", file=sys.stderr)
        if result.returncode:
            sys.exit(result.returncode)
        if "--app" in sys.argv:
            app_checks(str(Path(sys.argv[sys.argv.index("--app") + 1]).resolve()), Path(directory), data, base)
