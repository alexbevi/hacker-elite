# SPDX-License-Identifier: GPL-3.0-or-later
"""Check mission details and reply handoff with synthetic session data."""
import copy
import json
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import replace_text, write_json
from catalog_selection_fixture import translation_fixture
from desktop import fixtures
from world_mail import fixtures as mail_fixtures
from mission_expiry import timed_pack
from view_fixture import reader_field_fixture, reload_fixture, view_pack


def mission_fixtures(root, base):
    fixtures(root, base)
    tests = Path(__file__).resolve().parent
    shutil.copyfile(tests / "lua/scenarios/mission.lua", root / "mission.lua")
    shutil.copytree(tests / "fixtures/view-packs/alternate-mission", root / "mission-alternate")
    reload_fixture(root, "alternate-mission")
    editable = root / "alternate-mission"
    base_manifest = json.loads((base / "manifest.json").read_text(encoding="utf-8"))
    document = dict(base_manifest["view_modules"]["document"])
    shutil.copyfile(base / document["script"], editable / document["script"])
    mission = base_manifest["views"]["mission-details"]
    stock = (base / mission["script"]).read_text(encoding="utf-8")
    restore = "host.restore_alternate(host.alternate_active())"
    assert stock.count(restore) == 1
    for name, choice in (("reset-confirmation", "false"), ("force-confirmation", "true")):
        manifest = json.loads((editable / "replacement.json").read_text(encoding="utf-8"))
        script = f"src/ui/panes/{name}.lua"
        manifest["view_modules"] = {"document": document}
        manifest["views"]["alternate-mission"].update(script=script, imports=mission["imports"])
        (editable / script).write_text(stock.replace(restore, f"host.restore_alternate({choice})"), encoding="utf-8")
        write_json(editable / f"{name}.json", manifest)
    for name, result in (
        ("paused-poll", "first or elapsed >= interval"),
        ("invalid-poll", '"invalid"'),
    ):
        manifest = json.loads((editable / "original.json").read_text())
        script = f"{name}.lua"
        manifest["views"]["poll"] = {"script": script, "replaces": "hacker-elite:notification-poll"}
        (editable / script).write_text(f"""
return {{ready = function(speed, elapsed, interval, first, while_paused)
  assert(speed == 0 and interval == 2 and not first and not while_paused,
      ("Unexpected poll facts: %s %s %s %s %s"):format(speed, elapsed, interval, tostring(first), tostring(while_paused)))
  return {result}
end}}
""", encoding="utf-8")
        write_json(editable / f"{name}.json", manifest)
    reader_field_fixture(root, "alternate-mission", field="description", wrong_field="subject",
                         key="hacker-elite:desktop.mission.description", argument="description", reply_field="employer",
                         reply_prefills=(("invalid-prefill", "unknown", "mission"), ("blank-prefill", "blank", "none")))
    version = base_manifest["version"]
    reader = view_pack(root, version, "mission-reader-form", "notification-reader-form")
    (reader / "layout.lua").write_text('''local function empty() return "" end
        local function handle(kind, current)
            if kind == "message" then
                if current == "mission" then return "criminal.challenges" end
                return "pane.mail"
            end
            assert(kind == "mission")
            return "pane.mission"
        end
        return {open = empty, compose = empty, handle = handle}
        ''', encoding="utf-8")
    handoff = view_pack(root, version, "mission-notification-handoff", "mission-abandonment-handoff")
    (handoff / "layout.lua").write_text("""local function empty() return "" end
local function handle(messages, missions)
    assert(messages == 3 and missions == 0)
    host.open_notification("message", messages)
    return "notification"
end
return {open = empty, compose = empty, handle = handle}
""", encoding="utf-8")
    mail_fixtures(root / "failure-rules", base)
    timed_pack(root / "mission-timed")
    messages = json.loads((base / "locales/en.json").read_text())["messages"]
    for name, replacements in [
        ("translation", {
            "desktop.mission.title": "Contrat e\u0301",
            "session.owner.uplink": "Société e\u0301",
            "session.mission.test.description": "Mission Uplink -\nCopiez les données du serveur",
            "session.mission.test.details": "Ligne e\u0301\n" * 80 + "{target_file}\n{contact}",
        }),
        ("bad-title", {"desktop.mission.title": "\U0010ffff"}),
        ("bad-body", {"desktop.mission.body": "\U0010ffff {details}"}),
        ("bad-tip", {"desktop.mission.close.tooltip": "\U0010ffff"}),
        ("bad-header", {"desktop.mission.employer": "Émetteur " * 24 + "{employer}"}),
        ("bad-confirm", {"desktop.mission.abandon.confirm": "\U0010ffff"}),
        ("bad-reply", {"desktop.mission.reply.body": "\U0010ffff {description}"}),
    ]:
        selected = {key: copy.deepcopy(messages[key]) for key in replacements}
        for key, text in replacements.items():
            selected[key] = replace_text(selected[key], text)
        path = root / ("mission-" + name)
        manifest, _ = translation_fixture(
            path, namespace="hacker-elite", locale="en",
            messages=selected, replaces=list(selected),
        )
        manifest["requires"].append("messageformat-v1")
        manifest["dependencies"]["hacker-elite"] = "0.1.0"
        write_json(path / "manifest.json", manifest)


if __name__ == "__main__":
    contract, data, base = (Path(arg).resolve() for arg in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite mission ") as directory:
        mission_fixtures(Path(directory), base)
        for resume in [[], ["default"], ["custom"], ["campaign"], ["campaign-contact"]]:
            result = subprocess.run(
                [str(contract), directory, str(data), str(base),
                 str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf"), *resume],
                cwd=directory, capture_output=True, encoding="utf-8", timeout=240, check=False,
            )
            assert "mission-private-key" not in result.stdout + result.stderr
            print(result.stdout, end="")
            if result.returncode:
                raise RuntimeError(result.stderr)
