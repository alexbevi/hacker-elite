# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise selected clock policy and prepared-session clock ownership."""

import json
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack


def fixtures(root, base):
    for folder, remove in (
        ("without-scenes", ("world.plot-scene", "events.plot-scene")),
        ("without-scene-event", ("events.plot-scene",)),
    ):
        selected = root / folder
        shutil.copytree(base, selected)
        manifest_path = selected / "manifest.json"
        manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
        for target in remove:
            del manifest["behaviors"][target]
        write_json(manifest_path, manifest)

    admission = Path(__file__).with_name("fixtures") / "campaign-scene-admission.txt"
    (root / admission.name).write_bytes(admission.read_bytes())
    shutil.copyfile(Path(__file__).parent / "lua/scenarios/world_queue.lua", root / "world_queue.lua")
    shutil.copyfile(Path(__file__).parent / "lua/scenarios/recurring_clock.lua", root / "recurring_clock.lua")
    shutil.copyfile(Path(__file__).parent / "lua/scenarios/plot_scene_selection.lua", root / "plot_scene_selection.lua")
    shutil.copyfile(Path(__file__).parent / "lua/scenarios/plot_scene_dormant.lua", root / "plot_scene_dormant.lua")
    model = json.loads((base / "manifest.json").read_text(encoding="utf-8"))
    scene_source = Path(__file__).parent / "lua/scenarios/plot_target_order_rule.lua"
    for name, visit in (
        ("target-order-default", None),
        ("target-order-reversed", "for index = count, 1, -1 do host.visit(index) end"),
        ("target-order-incomplete", "host.visit(1)"),
    ):
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["id"] = "org.example.scene-rules"
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        manifest["requires"].extend(["plot-scene-v39", "campaign-state-v1"])
        scene = dict(model["behaviors"]["world.plot-scene"], script="scripts/scene.lua")
        scene.pop("imports", None)
        manifest["behaviors"] = {"scene": scene}
        manifest["replacements"] = {"hacker-elite:world.plot-scene": "scene"}
        shutil.copyfile(scene_source, folder / scene["script"])
        if visit is not None:
            manifest["requires"].append("plot-target-order-v1")
            order = dict(model["behaviors"]["world.plot-target-order"], script="scripts/order.lua")
            order.pop("imports")
            manifest["behaviors"]["order"] = order
            manifest["replacements"]["hacker-elite:world.plot-target-order"] = "order"
            (folder / order["script"]).write_text(
                f"return {{run = function(count) {visit}; return nil end}}", encoding="utf-8")
        write_json(folder / "manifest.json", manifest)

    placement = "world.plot-scene-reconciliation"
    for name, body in (
        ("defer-opening-placement", """
for index = 1, count do
    local opening = host.act(index) == 1 and host.scene(index) == 2
    host.place(index, not opening and host.admits(index))
end
"""),
        ("force-retained-placement", "host.place(1, true)"),
        ("omit-scene-placement", "host.place(1, false)"),
    ):
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["id"] = "org.example.plot-placement"
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        manifest["requires"].extend(["plot-scene-admission-v1", "plot-scene-reconciliation-v1"])
        manifest["behaviors"] = {"placement": dict(model["behaviors"][placement], script="scripts/placement.lua")}
        manifest["replacements"] = {f"hacker-elite:{placement}": "placement"}
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/placement.lua").write_text(
            f"return {{run = function(count)\n{body}\nreturn nil end}}", encoding="utf-8",
        )

    folder = root / "dormant-admission"
    manifest = gameplay_pack(folder)
    manifest["id"] = "org.example.dormant-admission"
    manifest["dependencies"] = {"hacker-elite": model["version"]}
    manifest["requires"].extend(["pack-plot-admission-policy-v2", "pack-plot-admission-policy-v1",
                                 "plot-scene-admission-v1"])
    selector = "world.plot-admission-policy"
    exports = {name: dict(operation) for name, operation in model["behaviors"][selector]["exports"].items()}
    exports["select_for_runner"].pop("optional")
    manifest["behaviors"] = {"selector": dict(model["behaviors"][selector], script="scripts/flow.lua", exports=exports)}
    manifest["replacements"] = {f"hacker-elite:{selector}": "selector"}
    write_json(folder / "manifest.json", manifest)
    (folder / "scripts/flow.lua").write_text("""
return {
    select = function() error("Expected runner availability") end,
    select_for_runner = function(requests_filter, runner_available)
        assert(not requests_filter and not runner_available)
        return "hacker-elite:world.plot-admit-all"
    end,
}
""", encoding="utf-8")

    sources = {
        "custom": "return {advance=function(speed,elapsed) if elapsed<=10 then return nil end; host.step(7,false,false); return nil end}",
        "silent": "return {advance=function() return nil end}",
        "negative": "return {advance=function() host.step(-1,false,false) end}",
        "large": "return {advance=function() host.step(4294967296,false,false) end}",
        "fraction": "return {advance=function() host.step(1.5,false,false) end}",
        "wrong": "return {advance=function() return true end}",
        "budget": "return {advance=function() while true do end end}",
        "failure": 'local n=0; return {advance=function() n=n+1; if n==1 then host.step(7,false,false); return nil end; error("clock fault") end}',
        "module": 'error("clock module")',
        "host": "return {advance=function() host.save(); host.step(1,false,false); return nil end}",
        "boot-gate": 'return {advance=function() error("boot gate") end}',
        "late-head": 'return {advance=function() host.step(7,true,true); error("late clock error") end}',
        "duplicate": 'return {advance=function() host.step(1,false,false); host.step(1,false,false) end}',
        "feature": "return {advance=function() host.step(7,false,false); return nil end}",
        "signature": "return {advance=function() host.step(7,false,false); return nil end}",
    }
    explicit_dates = {
        "offsets": """return {advance = function(speed, elapsed, date, head)
          if speed == 4 and elapsed > 150 and head > 0 then
            if head >= date then host.step(head - date + 5, 3, 2)
            else host.step(1, 0, 2) end
          end
          return nil
        end}""",
        "offset-late-failure": 'return {advance=function() host.step(15,3,2); error("late step") end}',
        "offset-underflow": 'return {advance=function() host.step(1,3,102); return nil end}',
        "offset-overflow": 'return {advance=function() host.step(15,4294967295,2); return nil end}',
        "offset-inversion": 'return {advance=function() host.step(15,3,2); return nil end}',
    }
    sources.update(explicit_dates)
    for name, source in sources.items():
        pack = root / name
        manifest = gameplay_pack(pack)
        manifest["id"] = "org.example.clock"
        if name != "feature":
            manifest["requires"].append("session-clock-v3" if name in explicit_dates else "session-clock-v2")
        manifest["dependencies"] = {"hacker-elite": "0.1.0"}
        manifest["behaviors"] = {
            "clock": {
                "script": "scripts/flow.lua",
                "exports": {
                    "advance": {
                        "function": "advance",
                        "arguments": ["integer"] * 4,
                        "result": "boolean" if name == "signature" else "nil",
                    }
                },
                "state_schema": None,
            }
        }
        manifest["replacements"] = {"hacker-elite:session.clock": "clock"}
        write_json(pack / "manifest.json", manifest)
        (pack / "scripts/flow.lua").write_text(source, encoding="utf-8")

    scene = '''return {run=function(date, act, scene)
        host.random(0, 9)
        if act == 1 and scene == 2 then
            host.news(1, "org.example.scene:first", "org.example.scene:details")
            host.schedule_scene(date - 1, 2, 1)
            host.schedule_scene(date + 600, 2, 2)
        elseif act == 2 and scene == 1 then
            host.news(1, "org.example.scene:second", "org.example.scene:details")
            host.schedule_scene(date - 1, 2, 4)
            host.schedule_scene(date + 600, 2, 3)
        elseif act == 2 and scene >= 2 and scene <= 4 then
            host.news(scene, "org.example.scene:second", "org.example.scene:details")
        else error("unexpected fixture scene") end
        FINISH
    end}'''
    for name, finish in [('scene', 'return nil'), ('scene-error', 'error("scene-private-failure")')]:
        pack = root / name
        manifest = gameplay_pack(pack)
        manifest['id'] = 'org.example.scene'
        manifest['dependencies'] = {'hacker-elite': '0.1.0'}
        manifest['requires'].append('plot-scene-v1')
        manifest['behaviors'] = {'scene': {'script': 'scripts/flow.lua', 'state_schema': None,
            'exports': {'run': {'function': 'run', 'arguments': ['integer'] * 3, 'result': 'nil'}}}}
        manifest['replacements'] = {'hacker-elite:world.plot-scene': 'scene'}
        write_json(pack / 'manifest.json', manifest)
        write_json(pack / 'locales/en.json', {'format_version': 1, 'locale': 'en', 'messages': {
            'first': 'Station opens', 'second': 'Weather service returns',
            'details': 'The island observatory resumed public reports.'}})
        (pack / 'scripts/flow.lua').write_text(scene.replace('FINISH', finish), encoding='utf-8')

    reserve_notice = 'host.reserve_event("org.example.reservations", "notice")'
    bind = ('host.bind("org.example.reservations:reserve", '
            '"world.scheduler-insertion", "world.retained-scene-insertion")')
    for name, reserve, selection in (
        ("reserved-event", reserve_notice, bind),
        ("unreserved-event", "do end", bind),
        ("duplicate-reservation", 'host.reserve_event("org.example.reservations", "notice"); '
                                  'host.reserve_event("org.example.reservations", "notice")', bind),
        ("excess-reservations", 'for _, name in ipairs({"recent-hack-check", "membership-fee", '
                                '"company-growth", "plot-scene", "loan-interest"}) do '
                                'host.reserve_event("hacker-elite", name) end', bind),
        ("missing-queue-policy", reserve_notice, ""),
        ("duplicate-queue-policy", reserve_notice, bind + "; " + bind),
        ("foreign-queue-policy", reserve_notice, bind.replace("org.example.reservations:", "org.other.pack:")),
    ):
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["id"] = "org.example.reservations"
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        target = "world.scheduler-reservations"
        manifest["requires"].append("world-queue-policy-v1")
        manifest["behaviors"] = {
            "reserve": dict(model["behaviors"][target], script="scripts/flow.lua"),
            "policy": dict(model["behaviors"]["world.queue-policy"], script="scripts/policy.lua"),
            "events.notice": dict(model["behaviors"]["events.membership-fee"], script="scripts/notice.lua"),
        }
        manifest["behaviors"]["events.notice"].pop("imports", None)
        manifest["replacements"] = {"hacker-elite:world.queue-policy": "policy"}
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/flow.lua").write_text(f"return {{reserve = function() {reserve}; return nil end}}", encoding="utf-8")
        (folder / "scripts/policy.lua").write_text(
            f"return {{select = function() {selection}\nreturn nil end}}", encoding="utf-8")
        (folder / "scripts/notice.lua").write_text(
            'return {accepts = function(payload) return payload == "" end, dispatch = function() return nil end}',
            encoding="utf-8")

    for name, body in (
        ("small-queue", 'host.ordinary_capacity(16); host.reserve_event("hacker-elite", "plot-scene")'),
        ("undersized-queue", "host.ordinary_capacity(1)"),
        ("overbooked-queue", 'host.ordinary_capacity(260); host.reserve_event("hacker-elite", "plot-scene")'),
        ("missing-capacity", ""),
    ):
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        manifest["requires"].append("world-scheduler-capacity-v1")
        target = "world.scheduler-reservations"
        manifest["behaviors"] = {"reserve": dict(model["behaviors"][target], script="scripts/flow.lua")}
        manifest["replacements"] = {f"hacker-elite:{target}": "reserve"}
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/flow.lua").write_text(
            f"return {{reserve = function() {body}\nreturn nil end}}", encoding="utf-8")

    folder = root / "unrelated-queue"
    manifest = gameplay_pack(folder)
    manifest["id"] = "org.other.pack"
    manifest["behaviors"] = {
        "reserve": dict(model["behaviors"]["world.scheduler-reservations"], script="scripts/flow.lua"),
    }
    write_json(folder / "manifest.json", manifest)
    (folder / "scripts/flow.lua").write_text(
        f"return {{reserve = function() {reserve_notice}; return nil end}}", encoding="utf-8")

    queue_selector = "world.queue-policy-selector"
    folder = root / "unavailable-named-policy"
    manifest = gameplay_pack(folder)
    manifest["id"] = "unavailable-named-policy"
    manifest["dependencies"] = {"hacker-elite": model["version"]}
    manifest["requires"].append("queue-policy-selection-v1")
    manifest["behaviors"] = {"selector": dict(model["behaviors"][queue_selector], script="scripts/select.lua")}
    manifest["replacements"] = {f"hacker-elite:{queue_selector}": "selector"}
    write_json(folder / "manifest.json", manifest)
    (folder / "scripts/select.lua").write_text(
        'return {select = function() host.bind("unavailable-named-policy:missing"); return nil end}', encoding="utf-8"
    )

    target = "world.retained-scene-insertion"
    for name, source in (
        ("retained-first-on-tie", """
local guard = (...).guard
return {position = function(date, count)
  guard.enter()
  for index = 1, count do
    if host.queued_date(index) >= date then return index end
  end
  return count + 1
end}
"""),
        ("retained-invalid-position", "return {position = function() return 1 end}"),
    ):
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        manifest["behaviors"] = {"position": dict(model["behaviors"][target], script="scripts/flow.lua")}
        manifest["replacements"] = {f"hacker-elite:{target}": "position"}
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/flow.lua").write_text(source, encoding="utf-8")
        if name == "retained-first-on-tie":
            manifest["behaviors"]["position"]["imports"] = ["guard"]
            manifest["behavior_modules"] = {"guard": {"script": "scripts/guard.lua"}}
            (folder / "scripts/guard.lua").write_text("""
local entered = false
return {enter = function()
  assert(not entered, "Queue candidates share private module state")
  entered = true
end}
""", encoding="utf-8")
            manifest["id"] = "org.example.queue"
            manifest["requires"].extend(("world-queue-policy-v1", "queue-policy-selection-v1"))
            manifest["behaviors"]["policy"] = dict(model["behaviors"]["world.queue-policy"], script="scripts/policy.lua")
            manifest["behaviors"]["reserve"] = dict(model["behaviors"]["world.scheduler-reservations"],
                                                     script="scripts/reserve.lua")
            manifest["behaviors"]["selector"] = dict(model["behaviors"][queue_selector], script="scripts/select.lua")
            manifest["replacements"] = {f"hacker-elite:{queue_selector}": "selector"}
            write_json(folder / "manifest.json", manifest)
            (folder / "scripts/select.lua").write_text(
                'return {select = function() host.bind("org.example.queue:policy"); return nil end}', encoding="utf-8")
            (folder / "scripts/policy.lua").write_text(
                'return {select = function() host.bind("org.example.queue:reserve", '
                '"org.example.queue:position", "org.example.queue:position"); return nil end}', encoding="utf-8")
            (folder / "scripts/reserve.lua").write_text(
                'return {reserve = function() host.reserve_event("hacker-elite", "plot-scene"); return nil end}', encoding="utf-8")

    play = 'host.run_plot_scene(host.plot_act(), host.plot_scene())'
    for name, body in {
        'scene-handler-legacy': 'assert(host.reschedule == nil); host.apply()',
        'scene-handler-mismatch': 'host.run_plot_scene(host.plot_act(), host.plot_scene() + 1)',
        'scene-handler-duplicate': play + '; host.apply()',
        'scene-handler-successor': play + '; host.reschedule(deadline + 45)',
        'scene-handler-omit': '',
        'scene-handler-incomplete': 'host.prepare_plot_scene(host.plot_act(), host.plot_scene())',
    }.items():
        pack = root / name
        manifest = gameplay_pack(pack)
        manifest['dependencies'] = {'hacker-elite': model['version']}
        if name == 'scene-handler-incomplete':
            manifest['requires'].extend(['plot-scene-v1', 'plot-scene-effects-v1'])
        event = 'events.plot-scene'
        declaration = dict(model['behaviors'][event], script='scripts/flow.lua')
        declaration.pop('one_shot', None)
        declaration.pop('event_effect', None)
        manifest['behaviors'] = {'event': declaration}
        manifest['replacements'] = {f'hacker-elite:{event}': 'event'}
        write_json(pack / 'manifest.json', manifest)
        (pack / 'scripts/flow.lua').write_text(
            'return {accepts=function(payload) return #payload > 0 end,'
            f'dispatch=function(_, deadline) {body}\nreturn nil end}}', encoding='utf-8')


    staged = 'host.prepare_plot_scene(host.plot_act(), host.plot_scene()); host.complete_plot_scene()'
    compatibility_handlers = {
        "compat-scene-apply": "host.apply()",
        "compat-scene-immediate": play,
        "compat-scene-staged": staged,
        "compat-scene-error": staged + '; error("scene-private-failure")',
        "compat-scene-flow-error": "host.apply()",
    }
    admission_handlers = {
        "scene-admission-default": "default",
        "scene-admission-selected": "selected",
        "scene-admission-authored": "org.example.scene-rules:admission",
        "scene-admission-foreign": "unrelated:admission",
        "scene-admission-missing": "",
    }
    completion_handlers = {
        "scene-completion-authored": "org.example.scene-rules:completion",
        "scene-completion-foreign": "unrelated:completion",
    }
    for name, target, finish in (
        ("selected-scene", "org.example.scene-rules:scene", "return nil"),
        ("selected-scene-error", "org.example.scene-rules:scene", 'error("scene-private-failure")'),
        ("selected-scene-foreign", "unrelated:scene", "return nil"),
        *((name, "org.example.scene-rules:scene", "return nil") for name in compatibility_handlers),
        *((name, "org.example.scene-rules:scene", "return nil") for name in admission_handlers),
        *((name, "org.example.scene-rules:scene", "return nil") for name in completion_handlers),
    ):
        pack = root / name
        manifest = gameplay_pack(pack)
        manifest["id"] = "org.example.scene-rules"
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        compatibility = name in compatibility_handlers
        manifest["requires"].extend(["plot-scene-v1", "campaign-state-v1", "world-event-handlers-v1"])
        if not compatibility or name in {"compat-scene-staged", "compat-scene-error"}:
            manifest["requires"].append("plot-scene-effects-v1")
        manifest["requires"].append("plot-scene-rule-selector-v1" if compatibility else "pack-plot-scene-rule-v1")
        event = "events.plot-scene"
        manifest["behaviors"] = {
            "event": dict(model["behaviors"][event], script="scripts/flow.lua"),
            "scene": {
                "script": "scripts/scene.lua",
                "state_schema": None,
                "exports": {"run": {"function": "run", "arguments": ["integer"] * 3, "result": "nil"}},
            },
        }
        manifest["behaviors"]["event"].pop("event_effect", None)
        if name in admission_handlers or name in completion_handlers:
            manifest["requires"].extend(["plot-event-admission-v1", "plot-scene-admission-v1"])
            manifest["behaviors"]["admission"] = dict(
                model["behaviors"]["world.plot-scene-admission"], script="scripts/admission.lua")
            (pack / "scripts/admission.lua").write_text(
                'return {admits = function(act, scene) return act == 9 and scene == 2 end}',
                encoding="utf-8")
        if name in completion_handlers:
            manifest["requires"].append("plot-scene-completion-v1")
            manifest["behaviors"]["completion"] = dict(
                model["behaviors"]["world.plot-scene-completion"], script="scripts/completion.lua")
            (pack / "scripts/completion.lua").write_text(
                'return {select = function(changed) return changed and "admission" or "" end}', encoding="utf-8")
        if name == "selected-scene":
            manifest["behaviors"]["events.copied-scene"] = dict(
                manifest["behaviors"]["event"], event_effect="plot-scene")
        manifest["replacements"] = {f"hacker-elite:{event}": "event"}
        if compatibility:
            selector = "world.plot-scene-compatibility"
            manifest["behaviors"]["selector"] = dict(model["behaviors"][selector], script="scripts/select.lua")
            manifest["replacements"][f"hacker-elite:{selector}"] = "selector"
            (pack / "scripts/select.lua").write_text(
                'return {select=function(act, scene) assert(act == 1 and scene == 2 or act == 2 and scene == 3); '
                f'host.bind({json.dumps(target)}); return nil end}}', encoding="utf-8")
        if name == "compat-scene-flow-error":
            flow = "world.plot-scene-legacy-dispatch"
            manifest["requires"].append("legacy-plot-scene-dispatch-v1")
            manifest["behaviors"]["legacy-flow"] = dict(model["behaviors"][flow], script="scripts/legacy_flow.lua")
            manifest["replacements"][f"hacker-elite:{flow}"] = "legacy-flow"
            (pack / "scripts/legacy_flow.lua").write_text(
                'return {run_legacy = function() host.prepare_plot_scene(); host.complete_plot_scene(); '
                'error("legacy flow failed before publication") end}', encoding="utf-8")
        write_json(pack / "manifest.json", manifest)
        write_json(pack / "locales/en.json", {"format_version": 1, "locale": "en", "messages": {
            "first": "Observatory opens", "next": "Observatory expands", "details": "News from the observatory."}})
        handler = compatibility_handlers.get(
            name, f'host.select_plot_scene({json.dumps(target)}); host.complete_plot_scene()')
        if admission_handlers.get(name) == "default":
            handler = f'host.select_plot_scene({json.dumps(target)}); host.complete_plot_scene("default")'
        elif name in admission_handlers:
            admission = json.dumps(admission_handlers[name])
            handler = (f'local changed = host.select_plot_scene({json.dumps(target)}); '
                       f'host.complete_plot_scene(changed and {admission} or "")')
        elif name in completion_handlers:
            policy = json.dumps(completion_handlers[name])
            handler = f'host.select_plot_scene({json.dumps(target)}); host.complete_plot_scene_with_policy({policy})'
        (pack / "scripts/flow.lua").write_text(
            'return {accepts = function(payload) return #payload > 0 end, '
            f'dispatch = function() {handler}; return nil end}}', encoding="utf-8")
        (pack / "scripts/scene.lua").write_text(f"""
local catalog = "org.example.scene-rules:"
return {{run = function(date, act, scene)
    local count = host.campaign_state_get("observatory-count", 0)
    host.random(0, 9)
    if act == 1 and scene == 2 then
        assert(count == 0)
        host.news(1, catalog .. "first", catalog .. "details")
        host.schedule_scene(date + 45, 2, 3)
        host.schedule_scene(date + 45, 9, 2)
    else
        assert(((act == 2 and scene == 3) or (act == 9 and scene == 2)) and count == 1)
        host.news(1, catalog .. "next", catalog .. "details")
    end
    host.campaign_state_set("observatory-count", count + 1)
    {finish}
end}}
""", encoding="utf-8")


    completion = "world.plot-scene-completion"
    for fixture, result in (
        ("completion-selected", 'changed and "org.example.scene-completion:admission" or ""'),
        ("completion-invalid", '""'),
    ):
        pack = root / fixture
        manifest = gameplay_pack(pack)
        manifest["id"] = "org.example.scene-completion"
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        manifest["requires"].extend(["plot-scene-completion-v1", "plot-scene-admission-v1"])
        manifest["behaviors"] = {
            "completion": dict(model["behaviors"][completion], script="scripts/completion.lua"),
            "admission": dict(model["behaviors"]["world.plot-scene-admission"], script="scripts/admission.lua"),
        }
        manifest["replacements"] = {f"hacker-elite:{completion}": "completion"}
        write_json(pack / "manifest.json", manifest)
        (pack / "scripts/completion.lua").write_text(
            f'return {{select = function(changed) return {result} end}}\n', encoding="utf-8")
        (pack / "scripts/admission.lua").write_text(
            'return {admits = function(act, scene) return act == 9 and scene == 2 end}\n', encoding="utf-8")

    for fixture, choice in (
        ("selected-admission", "org.example.scene-admission:observatory"),
        ("selected-admission-error", "org.example.scene-admission:observatory"),
        ("admit-all", "admit-all"),
        ("defer-all", "defer-all"),
        ("replaced-admit-all", "admit-all"),
    ):
        pack = root / fixture
        manifest = gameplay_pack(pack)
        manifest["id"] = "org.example.scene-admission"
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        manifest["requires"].extend(["pack-plot-admission-policy-v1", "plot-scene-admission-v1"])
        selector = "world.plot-admission-policy"
        rule = "world.plot-scene-admission"
        manifest["behaviors"] = {
            "selector": dict(model["behaviors"][selector], script="scripts/flow.lua",
                             exports={"select": model["behaviors"][selector]["exports"]["select"]}),
            "observatory": dict(model["behaviors"][rule], script="scripts/admission.lua"),
        }
        manifest["replacements"] = {f"hacker-elite:{selector}": "selector"}
        if fixture == "replaced-admit-all":
            manifest["replacements"]["hacker-elite:world.plot-admit-all"] = "observatory"
        write_json(pack / "manifest.json", manifest)
        (pack / "scripts/flow.lua").write_text(
            'return {select = function(requests_filter) assert(requests_filter); '
            f'return {json.dumps(choice)} end}}', encoding="utf-8")
        reject = ('if act == 9 and scene == 2 then error("successor rejected") end'
                  if fixture == "selected-admission-error" else '')
        admits = ('act == 9 and scene == 1' if fixture == "replaced-admit-all"
                  else '(act == 1 and scene == 2) or (act == 9 and (scene == 1 or scene == 2))')
        (pack / "scripts/admission.lua").write_text(f"""
return {{admits = function(act, scene)
    {reject}
    return {admits}
end}}
""", encoding="utf-8")


if __name__ == "__main__":
    contract, data, base = [str(Path(value).resolve()) for value in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix="hacker élite session clock ") as temp:
        fixtures(Path(temp), Path(base))
        result = subprocess.run(
            [contract, data, base, temp],
            cwd=temp,
            capture_output=True,
            encoding="utf-8",
            timeout=100,
            check=False,
        )
        assert "clock-private-key" not in result.stdout + result.stderr
        assert "scene-private-failure" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
        records = [json.loads(path.read_bytes()[8:-4])
                   for path in (Path(temp) / "retained-order-profile").glob("Agent.state?")]
        saved = max(records, key=lambda record: record["state"]["generation"])
        assert saved["version"] == 151, "Custom retained ties need the current record version"
