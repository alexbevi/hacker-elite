# SPDX-License-Identifier: GPL-3.0-or-later

"""Check pack mail presentation, captured identity and reply handoff."""

import copy
import hashlib
import json
import shutil
import subprocess
import sys
import tempfile
import time
from login_fixture import assert_returning_agent_preferences, returning_agent_command
from pathlib import Path

from catalog_fixture import message, replace_text, write_json
from catalog_selection_fixture import translation_fixture
from desktop import fixtures as desktop_fixtures
from gameplay_pack_fixture import gameplay_pack
from tiff_probe import tiff
from view_fixture import reader_field_fixture, reload_fixture, view_pack


def write_notice_schedule(path, entry, delay):
    path.write_text(f"""
        return {{{entry} = function(now)
          host.schedule("notice", "", now + {delay})
          return nil
        end}}
    """, encoding="utf-8")


def write_survey_form(path, left):
    path.write_text(f"""
        local function compose()
          host.text("request_survey", "notice-fixture:survey.request", "button", {left}, 200, 180, 24, "request", "")
          host.text("foreign_request", "notice-fixture:survey.request", "button", {left}, 230, 180, 24, "foreign", "")
          return "form"
        end
        local function handle(state, action)
          if action == "request" then host.command("pack.action", action) end
          if action == "foreign" then host.command("pack.action", "hacker-elite:request") end
          if action == "Escape" then host.command("pack.form.back", "") end
          return state
        end
        return {{ open = function() return "survey" end, compose = compose, handle = handle }}
    """, encoding="utf-8")


def use_queued_notice_dispatch(folder, pack):
    pack["requires"] += ["pack-event-queue-only-v2", "pack-event-cadence-v1"]
    name = "guard-legacy-notice"
    target = "hacker-elite:world.offer-expiry-compatibility"
    pack["behaviors"][name] = {
        "script": f"scripts/{name}.lua",
        "state_schema": None,
        "exports": {"bind": {"function": "bind", "arguments": ["string", "string"], "result": "nil"}},
    }
    pack["replacements"][target] = name
    (folder / pack["behaviors"][name]["script"]).write_text("""
        return {bind = function(owner)
          assert(owner ~= "notice-fixture", "Queue notice entered the native effect dispatcher")
          return nil
        end}
    """, encoding="utf-8")


def event_notice_pack(root, base, variant, body_key, after_notice="", *,
                      view_action=False, named_notice=False, before_notice="", queued=False):
    folder = root / f"mail-{variant}"
    pack = gameplay_pack(folder)
    pack["id"] = "notice-fixture"
    pack["dependencies"] = {"hacker-elite": json.loads((base / "manifest.json").read_text())["version"]}
    entry = "run" if view_action else "seed"
    target = "actions.request" if view_action else "opening-events"
    pack["requires"].append("pack-event-notice-v2" if named_notice else "pack-event-notice-v1")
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
    if queued:
        use_queued_notice_dispatch(folder, pack)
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
    write_notice_schedule(folder / "scripts/flow.lua", entry, 60)
    (folder / "scripts/notice.lua").write_text(f"""
        return {{
          accepts = function(payload) return payload == "" end,
          dispatch = function(_, deadline, now)
            assert(now > deadline)
            {before_notice}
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
        write_survey_form(folder / "scripts/survey.lua", 170)
    return folder


def fixtures(root, base):
    desktop_fixtures(root, base)
    for suffix, color in (("", (220, 0, 0)), ("_h", (0, 0, 220)), ("_c", (0, 220, 0))):
        (root / f"graphics/hud/email{suffix}.tif").write_bytes(
            tiff(24, 24, 3, bytes(color) * 24 * 24)
        )
    deletion = view_pack(root, "0.1.0", "mail-reject-deletion", "desktop-world-refresh")
    (deletion / "layout.lua").write_text("""
local function empty() return "" end
local function handle(notifications)
    if notifications then
        host.prepare_notifications()
        error("Rejected prepared inbox change")
    end
    return "prepared"
end
return {open = empty, compose = empty, handle = handle}
""", encoding="utf-8")
    handoff = view_pack(root, "0.1.0", "mail-delete-handoff", "mail-deletion-handoff")
    (handoff / "layout.lua").write_text("""
local function empty() return "" end
local function handle(messages)
    assert(messages == 1)
    host.open_notification("message", 1)
    return "notification"
end
return {open = empty, compose = empty, handle = handle}
""", encoding="utf-8")
    event_notice_pack(root, base, "event-notice", "notice-fixture:notice.body")
    event_notice_pack(root, base, "event-notice-error", "notice-fixture:notice.body",
                      'host.reschedule(deadline + 180); error("discard notice and successor")')
    event_notice_pack(root, base, "event-notice-dangling", "notice-fixture:notice.body",
                      'host.reschedule(deadline + 180); host.notice_text("body", "unconsumed", "draft")',
                      named_notice=True, queued=True)
    event_notice_pack(root, base, "event-notice-duplicate", "notice-fixture:notice.body",
                      named_notice=True,
                      before_notice='host.notice_text("body", "label", "survey"); '
                                  'host.notice_integer("body", "label", 1)')
    event_notice_pack(root, base, "event-notice-foreign", "undeclared:notice.body")
    event_notice_pack(root, base, "event-action", "notice-fixture:notice.body", view_action=True)
    unregistered = shutil.copytree(root / "mail-event-action", root / "unregistered-action")
    manifest = json.loads((unregistered / "manifest.json").read_text())
    manifest["requires"].remove("desktop-forms-v1")
    del manifest["views"]["survey"]["desktop_form"]
    write_json(unregistered / "manifest.json", manifest)
    reload_fixture(root, "alternate-mail")
    reader_field_fixture(root, "alternate-mail", field="subject", wrong_field="details",
                         key="hacker-elite:desktop.mail.subject", argument="value", reply_field="from")
    pack = root / "alternate-mail"
    manifest_path = pack / "replacement.json"
    manifest = json.loads(manifest_path.read_text())
    manifest["views"]["notice-strip"] = {
        "script": "src/notice_strip.lua",
        "replaces": "hacker-elite:hud-notifications",
    }
    appearance = "src/notice_appearance.lua"
    manifest["views"]["notice-appearance"] = {
        "script": appearance,
        "replaces": "hacker-elite:hud-notification-appearance",
    }
    (pack / appearance).write_text("""
return {select = function(kind, pointer, selected)
  if kind == "message" and selected then return "highlighted" end
  return pointer
end}
""", encoding="utf-8")
    write_json(manifest_path, manifest)
    invalid_appearance = copy.deepcopy(manifest)
    bad_appearance = "src/bad_notice_appearance.lua"
    invalid_appearance["views"]["notice-appearance"]["script"] = bad_appearance
    (pack / bad_appearance).write_text("""
return {select = function(kind, pointer, selected)
  if kind == "mission" and selected and pointer == "pressed" then return "missing" end
  return pointer
end}
""", encoding="utf-8")
    write_json(pack / "invalid-appearance.json", invalid_appearance)
    strip_source = """
return {
  open = function() return "strip" end,
  compose = function(_, _, height, kind)
    if kind then
      if kind == rejected then
        return host.value(kind == "message" and "description" or "subject")
      end
      if kind == "message" then return "Mail: " .. host.value("subject") end
      return "Mission: " .. host.value("description")
    end
    for _, kind in ipairs({"message", "mission"}) do
      host.image("reload-" .. kind .. " ", "hud/email.tif", "hud/email_h.tif", "hud/email_c.tif",
        40, height - 41, 24, 24, 100, kind, "hacker-elite:hud.notification.message.tooltip")
      host.flow(500, 30, 200, 100, "script")
      host.sound("newmail.wav", 25)
    end
    return "form"
  end,
  handle = function(state, action, selected)
    host.command(selected and "close" or "open", "")
    return state
  end,
}
"""
    (pack / "src/notice_strip.lua").write_text("local rejected\n" + strip_source, encoding="utf-8")
    invalid_dialog = copy.deepcopy(manifest)
    script = "src/bad_notice_dialog.lua"
    invalid_dialog["views"]["notice-strip"]["script"] = script
    source = strip_source.replace('    return "form"', '''    host.action_error(
      "hacker-elite:ui.action.failed.title", "hacker-elite:missing.notification.error")
    return "form"''')
    (pack / script).write_text("local rejected\n" + source, encoding="utf-8")
    write_json(pack / "invalid-notice-dialog.json", invalid_dialog)
    for variant, offset in (("independent-strips", ""), ("invalid-strip-offset", "unknown")):
        script = f"src/{variant}.lua"
        source = strip_source.replace(
            'host.flow(500, 30, 200, 100, "script")',
            'host.flow_from(kind == "message" and 500 or 620, 30, 200, 100, "script", '
            f'kind == "message" and "" or {json.dumps(offset)})',
        )
        (pack / script).write_text("local rejected\n" + source, encoding="utf-8")
        variant_manifest = copy.deepcopy(manifest)
        variant_manifest["views"]["notice-strip"]["script"] = script
        write_json(pack / f"{variant}.json", variant_manifest)
    for kind in ("message", "mission"):
        script = f"src/bad_{kind}_tooltip.lua"
        (pack / script).write_text(f"local rejected = {json.dumps(kind)}\n" + strip_source, encoding="utf-8")
        invalid_tooltip = {
            **manifest,
            "views": {**manifest["views"], "notice-strip": {**manifest["views"]["notice-strip"], "script": script}},
        }
        write_json(pack / f"invalid-{kind}-tooltip.json", invalid_tooltip)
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


def editable_notice_replay(command, root, pack):
    def snapshot(home):
        return {path.name: (path.stat().st_mtime_ns, path.read_bytes()) for path in home.iterdir() if path.is_file()}

    def saved_state(home):
        records = [json.loads(path.read_bytes()[8:-4])["state"] for path in home.glob("Mail1.state[01]")]
        return max(records, key=lambda state: state["generation"])

    def notices(state):
        return [row for row in state["world_schedule"]["events"] if row.get("pack", {}).get("owner") == "notice-fixture"]

    binary = Path(command[0])
    digest = hashlib.sha256(binary.read_bytes()).hexdigest()

    def replay(home, phase, save=False):
        before = snapshot(home)
        start = time.perf_counter()
        args = [*command, home, phase]
        if save:
            args.append("--save")
        result = subprocess.run(args, cwd=root, capture_output=True, text=True, timeout=50)
        assert result.returncode == 0, (phase, result.stderr)
        assert hashlib.sha256(binary.read_bytes()).hexdigest() == digest, "The driver changed between processes"
        if not save:
            assert snapshot(home) == before, "A read-only replay wrote its save"
        print(f"{phase}: {time.perf_counter() - start:.3f}s")
        return result.stdout.strip()

    checkpoint = root / "checkpoint"
    checkpoint.mkdir()
    original_gameplay = replay(checkpoint, "seed", save=True)
    original_files = snapshot(checkpoint)
    assert not notices(saved_state(checkpoint))

    def fork(name):
        return shutil.copytree(checkpoint, root / name)

    original = fork("original-action")
    assert replay(original, "request_pack_notice", save=True) == original_gameplay
    original_state = saved_state(original)
    original_event, = notices(original_state)
    assert original_event["date"] == original_state["date"] + 60

    write_survey_form(pack / "scripts/survey.lua", 230)
    catalog_path = pack / "locales/en.json"
    catalog = json.loads(catalog_path.read_text())
    catalog["messages"].update({
        "survey.request": message("Request revised survey"),
        "notice.subject": message("Survey revision"),
    })
    write_json(catalog_path, catalog)
    view_only = fork("view-edit")
    assert replay(view_only, "request_edited_notice", save=True) == original_gameplay
    assert notices(saved_state(view_only)) == [original_event]

    write_notice_schedule(pack / "scripts/flow.lua", "run", 120)
    manifest_path = pack / "manifest.json"
    manifest = json.loads(manifest_path.read_text())
    manifest["requires"].remove("pack-event-notice-v1")
    manifest["requires"] += ["pack-event-notice-v2", "messageformat-v1"]
    use_queued_notice_dispatch(pack, manifest)
    write_json(manifest_path, manifest)
    catalog["messages"]["notice.body"] = {
        "format": "icu-mf1",
        "text": "The {label} is ready. It has {sections, number} sections.",
        "arguments": {"label": "string", "sections": "integer"},
    }
    write_json(catalog_path, catalog)
    script = pack / "scripts/notice.lua"
    source = script.read_text(encoding="utf-8")
    script.write_text(source.replace("host.deliver_notice(", """
            assert(host.event_deadline == nil, "Queue notice received a game cadence host")
            host.notice_text("body", "label", "revised survey")
            host.notice_integer("body", "sections", 2)
            host.deliver_notice(""", 1), encoding="utf-8")
    assert replay(original, "dispatch_migrated_notice", save=True) != original_gameplay
    replay(original, "read_edited_notice")

    revised = fork("action-edit")
    edited_gameplay = replay(revised, "request_edited_notice", save=True)
    assert edited_gameplay != original_gameplay
    queued = saved_state(revised)
    revised_event, = notices(queued)
    assert revised_event == {**original_event, "date": queued["date"] + 120}

    assert replay(revised, "dispatch_edited_notice", save=True) == edited_gameplay
    delivered = saved_state(revised)
    assert not notices(delivered), "The delivered event remained queued"
    notice = delivered["messages"][-1]
    assert notice["body"]["behavior"] == "notice-fixture:events.notice"
    assert notice["body"]["arguments"] == {
        "label": {"type": "string", "value": "revised survey"},
        "sections": {"type": "integer", "value": 2},
    }
    assert replay(revised, "read_edited_notice") == edited_gameplay
    assert snapshot(checkpoint) == original_files, "The shared starting checkpoint changed"
    print(f"Form, action, catalog and saved consequence verified with driver {digest}")


if __name__ == "__main__":
    contract, data, base = (str(Path(a).resolve()) for a in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite mail ") as directory:
        root = Path(directory)
        tests = Path(__file__).resolve().parent
        shutil.copyfile(tests / "lua/scenarios/mail_reader.lua", root / "mail_reader.lua")
        command = [contract, directory, data, base, str(tests / "fixtures/calendar-fallback.ttf")]
        if sys.argv[4:] == ["--edit-loop"]:
            desktop_fixtures(root, Path(base))
            pack = event_notice_pack(root, Path(base), "event-action", "notice-fixture:notice.body", view_action=True)
            editable_notice_replay(command, root, pack)
            sys.exit(0)
        fixtures(root, Path(base))
        shutil.copytree(tests / "fixtures/view-packs/alternate-mail", root / "mail-alternate")
        result = subprocess.run(
            command,
            cwd=directory, capture_output=True, encoding="utf-8", timeout=280, check=False,
        )
        assert "mail-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        print(result.stderr, end="", file=sys.stderr)
        if result.returncode:
            sys.exit(result.returncode)
        if "--app" in sys.argv:
            app_checks(str(Path(sys.argv[sys.argv.index("--app") + 1]).resolve()), Path(directory), data, base)
