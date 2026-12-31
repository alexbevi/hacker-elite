# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise accepted and rejected world results through the real Desktop."""

import copy
import json
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import replace_text, write_json
from catalog_selection_fixture import translation_fixture
from desktop_connection import fixtures as desktop_fixtures
from links import scroll_images
from view_fixture import notice_scenario, view_pack
from gameplay_pack_fixture import behavior_script, gameplay_pack


def fixtures(root, base):
    desktop_fixtures(root, base)
    notice_scenario(root)
    scenario = Path(__file__).parent / "lua/scenarios/desktop_error_notices.lua"
    shutil.copyfile(scenario, root / scenario.name)
    rejected = view_pack(root, "0.1.0", "npc-bad-notice", "disconnect-notice")
    (rejected / "layout.lua").write_text('''local function empty() return "" end
    local function handle(source, lost)
      assert(source == "remote" and lost, "Expected an automatic disconnect with revoked logins")
      return "gateway.exchange"
    end
    return {open = empty, compose = empty, handle = handle}
    ''', encoding="utf-8")
    (root / "data").mkdir(exist_ok=True)
    (root / "data/wordlist.txt").write_text("amber birch cedar dawn ember")
    scroll_images(root)
    manifest = json.loads((base / "manifest.json").read_text())
    for name, target, source in [
        ("presentation-update", "desktop-update", """local ticks = 0
return { update = function()
    ticks = ticks + 1
    if ticks == 2 then error("presentation-private-marker") end
    host.hud()
    return "updated"
end }
"""),
        ("duplicate-service", "desktop-services", """local ticks = 0
return { update = function()
    ticks = ticks + 1
    host.report_errors()
    if ticks == 2 then host.report_errors() end
    return "updated"
end }
"""),
        ("omitted-world-update", "desktop-frame", """local ticks = 0
return { update = function()
    ticks = ticks + 1
    if ticks == 3 then return "updated" end
    if host.lan_radio_timers() and host.update_world()
        and host.update_presentation() and host.service_desktop() then
        return "updated"
    end
    return "retired"
end }
"""),
    ]:
        directory = root / name
        pack = gameplay_pack(directory)
        pack["id"] = "org.example." + name
        pack["requires"] = ["catalogs-v1", "views-v1"]
        pack["dependencies"] = {"hacker-elite": manifest["version"]}
        del pack["behaviors"], pack["replacements"]
        pack["views"] = {
            "update": {"script": "scripts/update.lua", "replaces": "hacker-elite:" + target}
        }
        write_json(directory / "manifest.json", pack)
        (directory / "scripts/update.lua").write_text(source)
    for mode, order in (
        ("clock-first", "clock save task-diagnostic file console view mail task"),
        ("invalid", "clock save task-diagnostic file console view mail clock"),
    ):
        view = view_pack(root, manifest["version"], "error-notices-" + mode, "desktop-error-notices")
        (view / "layout.lua").write_text(f'return {{order = function() return "{order}" end}}', encoding="utf-8")
    deferred = view_pack(root, manifest["version"], "error-notices-deferred", "desktop-error-notice-selection")
    (deferred / "layout.lua").write_text("""
local calls = 0
local function select(first, second)
    calls = calls + 1
    if calls == 1 then
        assert(first == "save" and second == "clock")
        return ""
    end
    if second == "clock" then return second end
    assert(first == "save" and second == nil)
    return first
end
return {select = select}
""", encoding="utf-8")
    unavailable = view_pack(root, manifest["version"], "error-notices-unavailable", "desktop-error-notice-selection")
    (unavailable / "layout.lua").write_text('return {select = function() return "task" end}', encoding="utf-8")
    for mode in ("custom-text", "rejected-text", "unrenderable-text"):
        name = "error-notices-" + mode
        view = view_pack(root, manifest["version"], name, "desktop-error-notice-text", {
            "title": "Pack error" if mode != "unrenderable-text" else "\U0010ffff",
            "save": "Pack says the session could not be saved.",
            "clock": "Pack says the clock has stopped.",
        })
        finish = 'error("Rejected after selecting text")' if mode == "rejected-text" else 'return "notice"'
        (view / "layout.lua").write_text(f"""
local function empty() return "" end
local function handle(kind, reference)
    assert(kind == "save" or kind == "clock")
    assert(reference == (kind == "save" and "HE-41" or ""))
    host.notice("{name}:title", "{name}:" .. kind)
    {finish}
end
return {{open = empty, compose = empty, handle = handle}}
""", encoding="utf-8")
    reload_id = "error-notices-reload"
    notices = view_pack(root, manifest["version"], reload_id, "desktop-error-notices", {
        "title": "Reloaded notices",
        "save": "Reloaded save warning.",
        "clock": "Reloaded clock warning.",
    })
    initial = json.loads((notices / "manifest.json").read_text(encoding="utf-8"))
    (notices / "layout.lua").write_text(
        'return {order = function() return "save clock task-diagnostic file console view mail task" end}',
        encoding="utf-8",
    )
    accepted = copy.deepcopy(initial)
    accepted["views"]["window"]["script"] = "clock-first.lua"
    accepted["views"]["selector"] = {
        "script": "selector.lua", "replaces": "hacker-elite:desktop-error-notice-selection",
    }
    accepted["views"]["text"] = {
        "script": "text.lua", "replaces": "hacker-elite:desktop-error-notice-text",
    }
    (notices / "clock-first.lua").write_text(
        'return {order = function() return "clock save task-diagnostic file console view mail task" end}',
        encoding="utf-8",
    )
    (notices / "selector.lua").write_text("""
return {select = function(first, second)
    assert(first == "clock" and second == "save" or first == "save" and second == nil)
    return first
end}
""", encoding="utf-8")
    (notices / "text.lua").write_text(f"""
local function empty() return "" end
local function handle(kind, reference)
    assert(kind == "clock" and reference == "" or kind == "save" and reference == "HE-41")
    host.notice("{reload_id}:title", "{reload_id}:" .. kind)
    return "notice"
end
return {{open = empty, compose = empty, handle = handle}}
""", encoding="utf-8")
    write_json(notices / "accepted.json", accepted)
    rejected = copy.deepcopy(accepted)
    rejected["views"]["window"]["script"] = "layout.lua"
    rejected["views"]["selector"]["script"] = "rejected.lua"
    del rejected["views"]["text"]
    (notices / "rejected.lua").write_text("return {}", encoding="utf-8")
    write_json(notices / "rejected.json", rejected)

    quiet_frames = view_pack(root, manifest["version"], "quiet-frames", "desktop-frame-activity")
    (quiet_frames / "layout.lua").write_text('return { sources = function() return "" end }\n')
    frame_manifest = json.loads((quiet_frames / "manifest.json").read_text())
    frame_manifest["views"]["tooltip"] = {"script": "tooltip.lua", "replaces": "hacker-elite:tooltip"}
    write_json(quiet_frames / "manifest.json", frame_manifest)
    (quiet_frames / "tooltip.lua").write_text("""return { compose = function(screen, width, height)
        assert(screen == "desktop")
        host.bar(40, height - 20, 300, 20, 8, 3, 12, 20, 25)
        return "form"
    end }
    """)
    quiet_redraw = view_pack(root, manifest["version"], "quiet-redraw", "desktop-frame-activity")
    (quiet_redraw / "layout.lua").write_text(
        'return { sources = function() host.select_redraw_sources(""); return nil end }\n', encoding="utf-8"
    )
    shutil.copyfile(Path(__file__).parent / "lua/scenarios/desktop_activity.lua", root / "desktop_activity.lua")
    frame_reload = view_pack(root, manifest["version"], "frame-development", "desktop-frame-policies")
    (frame_reload / "layout.lua").write_text("""return {select = function()
      host.bind("frame-development:initial-frame", "frame-development:desktop-update", "frame-development:initial-services")
      return nil
    end}
    """, encoding="utf-8")
    frame_manifest_path = frame_reload / "manifest.json"
    frame_manifest = json.loads(frame_manifest_path.read_text())
    for target, script in (("desktop-frame", "frame"), ("desktop-update", "update"), ("desktop-services", "services"),
                           ("desktop-frame-activity", "frame_activity")):
        filename = f"{script}.lua"
        (frame_reload / filename).write_bytes((base / "src/app/desktop" / filename).read_bytes())
        frame_manifest["views"][target] = {"script": filename}
        if target == "desktop-frame-activity":
            frame_manifest["views"][target]["replaces"] = f"hacker-elite:{target}"
    frame_manifest["views"]["initial-frame"] = {"script": "initial_frame.lua"}
    (frame_reload / "initial_frame.lua").write_text("""local frames = 0
    return {update = function()
      frames = frames + 1
      if not host.update_world() or not host.update_presentation() then return "retired" end
      if frames % 2 == 1 and not host.service_desktop() then return "retired" end
      return "updated"
    end}
    """, encoding="utf-8")
    frame_manifest["views"]["initial-services"] = {"script": "initial_services.lua"}
    (frame_reload / "initial_services.lua").write_text("""local calls = 0
    return {update = function()
      calls = calls + 1
      if not host.consume_actions() then return "retired" end
      if calls > 1 and not host.tick_tasks() then return "retired" end
      return "updated"
    end}
    """, encoding="utf-8")
    write_json(frame_manifest_path, frame_manifest)
    shutil.copyfile(Path(__file__).parent / "lua/scenarios/desktop_frame_reload.lua", root / "desktop_frame_reload.lua")
    for name, decision in (("worker-speed", "speed == 2 and mail"), ("worker-invalid", '"invalid"')):
        view = view_pack(root, manifest["version"], name, "world-worker-eligibility")
        (view / "layout.lua").write_text(
            f'return {{ eligible = function(speed, due_event, mail) return {decision} end }}\n')
    activity_worker = view_pack(root, manifest["version"], "worker-activity", "world-worker-eligibility")
    (activity_worker / "layout.lua").write_text("""
return {eligible = function(speed, due_event, mail, activity)
    return speed == 3 and activity and not due_event and not mail
end}
""", encoding="utf-8")
    refresh_target = "desktop-world-refresh"
    prepare_notifications_and_finance = (
        "if notifications then host.prepare_notifications() end\n"
        "  if finance then host.prepare_finance() end"
    )
    for mode, steps in (
        ("reversed", ("if status then host.prepare_status() end", prepare_notifications_and_finance)),
        ("omitted", (prepare_notifications_and_finance,)),
        ("duplicate", (prepare_notifications_and_finance,
                       "if status then host.prepare_status(); host.prepare_status() end")),
    ):
        view = view_pack(root, manifest["version"], "world-refresh-" + mode, refresh_target)
        sequence = "\n  ".join(steps)
        (view / "layout.lua").write_text(f"""
local function empty() return "" end
local function handle(notifications, finance, status)
  {sequence}
  return "prepared"
end
return {{open = empty, compose = empty, handle = handle}}
""", encoding="utf-8")
    for mode, action in (
        ("status-deferred", 'return "status-reopen"'),
        ("status-rejected", 'host.prepare_status(); error("Rejected scheduled Status preview")'),
    ):
        view = view_pack(root, manifest["version"], "world-refresh-" + mode, refresh_target)
        (view / "layout.lua").write_text(f"""
local function empty() return "" end
local function handle(notifications, finance, status, _, _, _, _, pane, _, _, uplink, neuromancer)
  if notifications then host.prepare_notifications() end
  if finance then host.prepare_finance() end
  if pane == "status" and uplink then
    assert(status and not neuromancer)
    {action}
  end
  return "prepared"
end
return {{open = empty, compose = empty, handle = handle}}
""", encoding="utf-8")
    shutil.copyfile(Path(__file__).parent / "lua/scenarios/status_world.lua", root / "status_world.lua")
    for name, choice in (("npc-map-keep", "keep"), ("npc-map-invalid", "unknown")):
        view = view_pack(root, manifest["version"], name, "disconnect-map-handoff")
        (view / "layout.lua").write_text(f"""
local function empty() return "" end
return {{open = empty, compose = empty, handle = function(source)
    assert(source == "remote", "Expected world-driven disconnection")
    return "{choice}"
end}}
""", encoding="utf-8")
    remote_target = "remote-world-refresh"
    rejected = view_pack(root, manifest["version"], "remote-refresh-rejected", remote_target)
    (rejected / "layout.lua").write_text(
        """local function empty() return "" end
return {open = empty, compose = empty, handle = function() return "unavailable" end}
""",
        encoding="utf-8",
    )
    target = "remote-world-replacement"
    replacement = (base / manifest["views"][target]["script"]).read_text(encoding="utf-8")
    rejected = view_pack(root, manifest["version"], "remote-replacement-rejected", target)
    marker = 'return site .. ".userid"'
    assert replacement.count(marker) == 1
    invalid_form = """
    assert(site == "files" and not closed and revoked and had_principal)
    return "company.userid"
    """.strip()
    (rejected / "layout.lua").write_text(replacement.replace(marker, invalid_form), encoding="utf-8")
    for name, choice in (("reset-map-collapse", "collapse"), ("reset-map-invalid", "invalid")):
        policy = view_pack(root, manifest["version"], name, "remote-page-map-handoff")
        (policy / "layout.lua").write_text(f"""
local function empty() return "" end
local function handle(kind, operation, transition)
  if transition == "world" then
    assert(kind == "file-server" and operation == "files.userid")
    return "{choice}"
  end
  assert(transition == nil)
  return "collapse"
end
return {{open = empty, compose = empty, handle = handle}}
""", encoding="utf-8")
    audio_target = "world-update-audio"
    audio = (base / manifest["views"][audio_target]["script"]).read_text()
    for mode, source in (
        ("custom", audio.replace('"success.wav", 25', '"runsoftware.wav", 75')),
        ("rejected", audio.replace('return ""', 'return "rejected"', 1)),
    ):
        view = view_pack(root, manifest["version"], "world-cues-" + mode, audio_target)
        (view / "layout.lua").write_text(source)
    presentation_target = "world-update-presentation"
    presentation = (base / manifest["views"][presentation_target]["script"]).read_text()
    refresh = "  if refresh then host.prepare_refresh() end"
    cues = "  if cues then host.prepare_cues() end"
    for mode, source in (
        ("cues-first", presentation.replace(refresh + "\n" + cues, cues + "\n" + refresh)),
        ("omitted", presentation.replace(refresh, "")),
        ("wrong-route", presentation.replace('return "remote"', 'return "disconnect"')),
    ):
        view = view_pack(root, manifest["version"], "world-presentation-" + mode, presentation_target)
        (view / "layout.lua").write_text(source, encoding="utf-8")
    deferred = view_pack(root, manifest["version"], "world-presentation-memory-deferred", presentation_target)
    (deferred / "layout.lua").write_text(
        presentation.replace('return "memory-and-remote"', 'return "remote"'), encoding="utf-8"
    )
    memory = view_pack(root, manifest["version"], "memory-preflight-only", "desktop-update")
    desktop_update = (base / manifest["views"]["desktop-update"]["script"]).read_text(encoding="utf-8")
    (memory / "layout.lua").write_text(
        desktop_update.replace(' or (running and form == "memory")', ""), encoding="utf-8"
    )
    scenario = Path(__file__).parent / "lua/scenarios/program_delivery.lua"
    shutil.copyfile(scenario, root / scenario.name)
    directory = root / "send-provider"
    pack = gameplay_pack(directory)
    pack["id"] = "org.example.send-error"
    pack["requires"].append("world-mail-v8")
    pack["dependencies"] = {"hacker-elite": manifest["version"]}
    declaration = copy.deepcopy(manifest["behaviors"]["world.mail"])
    declaration["script"] = "scripts/send.lua"
    pack["behaviors"] = {"mail": declaration}
    pack["replacements"] = {"hacker-elite:world.mail": "mail"}
    write_json(directory / "manifest.json", pack)
    source = (base / manifest["behaviors"]["world.mail"]["script"]).read_text()
    source = source.replace(
        "route = function(recipient, agent)\n",
        'route = function(recipient, agent)\n    error("send-provider-private-marker")\n',
    )
    (directory / "scripts/send.lua").write_text(source)
    directory = root / "program-disconnect"
    pack = gameplay_pack(directory)
    pack["id"] = "org.example.program-disconnect"
    pack["dependencies"] = {"hacker-elite": manifest["version"]}
    pack["requires"].append("plot-scene-v16")
    scene = copy.deepcopy(manifest["behaviors"]["world.plot-scene"])
    scene["script"] = "scripts/scene.lua"
    pack["behaviors"] = {"scene": scene}
    pack["replacements"] = {"hacker-elite:world.plot-scene": "scene"}
    write_json(directory / "manifest.json", pack)
    write_json(directory / "locales/en.json", {"format_version": 1, "locale": "en", "messages": {
        "from": "Survey Office", "subject": "Survey equipment", "body": "The survey tool is attached."}})
    (directory / scene["script"]).write_text(r'''return {run=function(date, act, scene)
      assert(act == 7)
      local prefix = "org.example.program-disconnect:"
      local notice = host.notice(0, "Survey Office", prefix.."from", prefix.."subject", prefix.."body")
      local title = scene == 2 and "Survey \u{10FFFF}" or "Survey tool"
      host.notice_attach_program(notice, title, 2, 1.25, 24)
      return nil
    end}''')
    original = json.loads((base / "locales/en.json").read_text(encoding="utf-8"))[
        "messages"
    ]
    folder=root/'reward-silent'
    pack=gameplay_pack(folder);pack['id']='org.example.reward-silent'
    pack['requires'].append('world-mail-v12');pack['dependencies']={'hacker-elite':manifest['version']}
    declaration=copy.deepcopy(manifest['behaviors']['world.mail']);declaration['script']='scripts/reward.lua'
    pack['behaviors']={'mail':declaration};pack['replacements']={'hacker-elite:world.mail':'mail'}
    write_json(folder/'manifest.json',pack)
    source=behavior_script(base, 'world.mail').read_text();start=source.index('  process = function(event)')
    (folder/'scripts/reward.lua').write_text(source[:start]+'''  process=function(event)
    assert(event=="recipient")
    host.pay(-1,prefix .. "payment.description"); host.complete(0)
    return "processed"
  end,
}
''')
    for name, entries in [
        ("bad-status", {"desktop.status.rating.uplink.beginner": "\U0010ffff"}),
        ("send-glyph", {"mail.returned.subject": "\U0010ffff"}),
        ("interest-glyph", {"loan-interest.subject": "\U0010ffff"}),
        ("reward-glyph", {"missions.fine.description": "\U0010ffff {amount}"}),
        ("send-french", {"session.mission.test.description": "Mission Uplink -\nCopiez les données du serveur"}),
        (
            "bad-finance",
            {
                "desktop.finance.total": "{balance,plural,=3000 {Balance : 3000 credits} other {\U0010ffff}}"
            },
        ),
    ]:
        messages = {key: copy.deepcopy(original[key]) for key in entries}
        for key, value in entries.items():
            messages[key] = replace_text(messages[key], value)
        directory = root / name
        pack, _ = translation_fixture(
            directory,
            namespace="hacker-elite",
            locale="en",
            messages=messages,
            replaces=list(entries),
        )
        pack["requires"].append("messageformat-v1")
        pack["dependencies"]["hacker-elite"] = "0.1.0"
        write_json(directory / "manifest.json", pack)


if __name__ == "__main__":
    contract, data, base = (Path(value).resolve() for value in sys.argv[1:4])
    example = (
        Path(sys.argv[sys.argv.index("--rule-pack") + 1]).resolve()
        if "--rule-pack" in sys.argv
        else Path(__file__).resolve().parent.parent / "tests/fixtures/rule-packs/org.example.mail"
    )
    with tempfile.TemporaryDirectory(prefix="hacker élite desktop world ") as directory:
        root = Path(directory)
        fixtures(root, base)
        result = subprocess.run(
            [
                str(contract),
                str(root),
                str(data),
                str(base),
                str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf"),
                str(example),
                *(["--npc"] if "--npc" in sys.argv else []),
            ],
            cwd=root,
            capture_output=True,
            text=True,
            encoding="utf-8",
            timeout=180,
            check=False,
        )
        assert "world-ui-private-key" not in result.stdout + result.stderr
        assert "ordinary-private-key" not in result.stdout + result.stderr
        assert "send-provider-private-marker" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
