# SPDX-License-Identifier: GPL-3.0-or-later
"""Check native/custom expiry decisions, shared dispatch and process continuation."""
import copy
import json
import shutil
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from mission_board import mission_pack
from gameplay_pack_fixture import gameplay_pack


def timed_pack(timed):
    mission_pack(timed, "timed")
    path = timed / "manifest.json"
    manifest = json.loads(path.read_text())
    manifest["missions"]["late"] = "sample.flow"
    manifest["behaviors"]["sample.flow"]["exports"].update({
        "deadline": {"function": "deadline", "arguments": ["integer"], "result": "integer"},
        "evaluate": {"function": "evaluate", "arguments": ["string", "string", "boolean"],
                     "result": "boolean"},
    })
    write_json(path, manifest)
    script = timed / "scripts/flow.lua"
    script.write_text(script.read_text().rstrip().removesuffix("}") +
                      ", deadline = function(date) return date + 5 end"
                      ", evaluate = function(requested, submitted, encrypted) "
                      "return requested == submitted and not encrypted end }\n")



def expiry_script(body, deadline="initial and date or date + 604800", prefix=""):
    return f"""{prefix}
return {{
  expire = function(now)
    {body}
  end,
  next_deadline = function(date, initial) return {deadline} end,
}}
"""


def remove_old_offers(age, first=2):
    return f"""
for index = host.offer_count(), {first}, -1 do
    if host.offer_date(index) + {age} < now then host.remove(host.offer_id(index)) end
end
"""


def fixtures(root, base):
    timed_pack(root / "timed")
    model = json.loads((base / 'manifest.json').read_text())
    event_target = "events.mission-deadline"
    event_declaration = model["behaviors"][event_target]
    scheduling_target = "missions.assignment-scheduling"
    for name, finish in (("deadline-postponed", "return nil"), ("deadline-schedule-error", 'error("scheduling interrupted")')):
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        manifest["requires"].append("mission-assignment-scheduling-v1")
        declaration = dict(model["behaviors"][scheduling_target], script="scripts/scheduling.lua")
        manifest["behaviors"] = {"scheduling": declaration}
        manifest["replacements"] = {"hacker-elite:" + scheduling_target: "scheduling"}
        write_json(folder / "manifest.json", manifest)
        (folder / declaration["script"]).write_text(
            'return {run = function()\n'
            '  host.queue_assignment_deadline("mission-deadline", host.authored_deadline() + 7)\n'
            f'  {finish}\nend}}\n', encoding="utf-8")

    def write_deadline_event(folder, manifest, dispatch):
        declaration = dict(event_declaration)
        declaration.pop("imports", None)
        declaration.pop("event_effect", None)
        declaration["script"] = "scripts/event.lua"
        manifest["behaviors"]["event"] = declaration
        manifest["replacements"]["hacker-elite:" + event_target] = "event"
        (folder / declaration["script"]).write_text(
            "local function accepts() return true end\n"
            f"local function dispatch()\n  {dispatch}\n  return nil\nend\n"
            "return { accepts = accepts, dispatch = dispatch }\n", encoding="utf-8")

    def write_deadline_compatibility(folder, manifest, select):
        target = "missions.deadline-compatibility"
        declaration = copy.deepcopy(model["behaviors"][target])
        declaration["script"] = "scripts/compatibility.lua"
        manifest["requires"].append("deadline-compatibility-v1")
        manifest["behaviors"]["compatibility"] = declaration
        manifest["replacements"]["hacker-elite:" + target] = "compatibility"
        (folder / declaration["script"]).write_text(
            f"return {{select = function() {select}; return nil end}}\n", encoding="utf-8")

    for name, outcome in {
        "deadline-keep": 'return definition ~= "org.example.timed:late"',
        "deadline-error": 'if definition == "org.example.timed:late" then while true do end end; return true',
    }.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        manifest["requires"].append("mission-deadline-v1")
        declaration = copy.deepcopy(model["behaviors"]["missions.deadline"])
        declaration["script"] = "scripts/flow.lua"
        manifest["behaviors"] = {"deadline": declaration}
        manifest["replacements"] = {}
        if name == "deadline-keep":
            manifest["requires"].extend(["world-event-handlers-v1", "pack-mission-deadline-rule-v1"])
            rule = manifest["id"] + ":deadline"
            write_deadline_event(folder, manifest,
                                 'assert(host.assignment_present()); '
                                 f'if host.select_assignment_expiry("{rule}") then host.expire_assignment() end')
            write_deadline_compatibility(folder, manifest, 'error("Named handler used compatibility")')
        else:
            manifest["replacements"]["hacker-elite:missions.deadline"] = "deadline"
        write_json(folder / "manifest.json", manifest)
        (folder / declaration["script"]).write_text(
            'return {expire = function(id, definition, date, deadline)\n'
            '  assert(id > 0 and deadline + 1 == date)\n'
            f'  {outcome}\n'
            'end}\n'
        )
    for name, dispatch in {
        "deadline-apply": "host.apply()",
        "deadline-legacy-check": "if host.expiry_allowed() then host.expire_assignment() end",
        "deadline-legacy-selected": "host.apply()",
        "deadline-legacy-invalid": "if host.expiry_allowed() then host.expire_assignment() end",
        "deadline-unchecked": "host.expire_assignment()",
        "deadline-repeat-removal": "assert(host.expiry_allowed()); host.expire_assignment(); host.expire_assignment()",
        "deadline-legacy-incomplete-flow": "host.apply()",
        "deadline-legacy-failed-flow": "host.apply()",
    }.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        manifest["behaviors"] = {}
        manifest["replacements"] = {}
        write_deadline_event(folder, manifest, dispatch)
        if name == "deadline-legacy-selected":
            manifest["requires"].append("mission-deadline-v1")
            declaration = copy.deepcopy(model["behaviors"]["missions.deadline"])
            declaration["script"] = "scripts/flow.lua"
            manifest["behaviors"]["deadline"] = declaration
            (folder / declaration["script"]).write_text(
                'return {expire = function(_, definition) return definition ~= "org.example.timed:late" end}',
                encoding="utf-8")
            write_deadline_compatibility(folder, manifest, f'host.bind("{manifest["id"]}:deadline")')
        elif name == "deadline-legacy-invalid":
            write_deadline_compatibility(folder, manifest, 'host.bind("org.example.unrelated:deadline")')
        elif name in ("deadline-legacy-incomplete-flow", "deadline-legacy-failed-flow"):
            target = "missions.deadline-legacy-effects"
            declaration = dict(model["behaviors"][target], script="scripts/legacy.lua")
            declaration.pop("imports", None)
            manifest["requires"].append("legacy-assignment-expiry-v1")
            manifest["behaviors"]["legacy-flow"] = declaration
            manifest["replacements"]["hacker-elite:" + target] = "legacy-flow"
            body = "assert(host.expiry_allowed())"
            if name == "deadline-legacy-failed-flow":
                body += "; host.expire_assignment(); while true do end"
            (folder / declaration["script"]).write_text(
                f"return {{run = function() {body}; return nil end}}", encoding="utf-8")
        write_json(folder / "manifest.json", manifest)

    folder = root / "deadline-registration"
    manifest = gameplay_pack(folder)
    manifest["dependencies"] = {"hacker-elite": model["version"]}
    manifest["requires"].extend(["world-event-handlers-v1", "mission-deadline-v1", "pack-mission-deadline-rule-v1"])
    manifest["requires"].append("mission-assignment-scheduling-v1")
    event = dict(event_declaration, script="scripts/event.lua")
    event.pop("imports", None)
    unregistered = dict(event)
    unregistered.pop("event_effect")
    deadline = dict(model["behaviors"]["missions.deadline"], script="scripts/expiry.lua")
    manifest["behaviors"] = {
        "events.registered": event,
        "events.unregistered": unregistered,
        "deadline": deadline,
        "scheduling": dict(model["behaviors"][scheduling_target], script="scripts/scheduling.lua"),
    }
    manifest["replacements"] = {"hacker-elite:" + scheduling_target: "scheduling"}
    (folder / "scripts/scheduling.lua").write_text(
        'return {run = function()\n'
        f'  host.queue_assignment_deadline("{manifest["id"]}:registered", host.authored_deadline())\n'
        '  return nil\nend}\n', encoding="utf-8")
    (folder / "scripts/event.lua").write_text("""
return {
  accepts = function() return true end,
  dispatch = function()
    if host.assignment_present() and host.select_assignment_expiry("deadline") then
      host.expire_assignment()
    end
    return nil
  end,
}
""", encoding="utf-8")
    (folder / "scripts/expiry.lua").write_text(
        "return {expire = function(_, _, now, due) return now > due end}\n", encoding="utf-8")
    write_json(folder / "manifest.json", manifest)

    staged = 'host.prepare_board_housekeeping("missions.expire"); '
    legacy_staged = ("host.prepare_offer_expiry(); host.prune_offer_expiry_logs(); "
                     "host.prune_offer_expiry_news(); host.remove_expired_offers(); "
                     "host.reschedule(host.next_deadline())")
    legacy_flows = {
        "offer-handler-flow-incomplete": "host.prepare_board_housekeeping(); host.prune_offer_expiry_logs()",
        "offer-handler-flow-failed": "host.prepare_board_housekeeping(); host.prune_offer_expiry_logs(); "
                                     "host.prune_offer_expiry_news(); host.remove_expired_offers(); while true do end",
    }
    for name, body in {
        "offer-handler-packed-v1": 'host.apply_board_housekeeping("missions.expire"); '
                                   'host.reschedule(host.event_deadline("missions.expire"))',
        "offer-handler-staged-partial": staged + 'host.remove_expired_offers(); '
                                                 'host.reschedule(host.event_deadline("missions.expire"))',
        "offer-handler-staged-duplicate": staged + 'host.prune_offer_expiry_news(); host.prune_offer_expiry_news()',
        "offer-handler-legacy": "host.apply(); host.reschedule(host.next_deadline())",
        "offer-handler-flow-incomplete": "host.apply(); host.reschedule(host.next_deadline())",
        "offer-handler-flow-failed": 'host.apply_board_housekeeping("missions.expire"); '
                                     'host.reschedule(host.event_deadline("missions.expire"))',
        "offer-handler-named-only": 'assert(host.apply == nil and host.next_deadline == nil); '
                                    'host.expire_offers(); host.reschedule(host.offer_expiry_deadline(deadline))',
        "offer-handler-invalid-binding": "host.apply(); host.reschedule(host.next_deadline())",
        "offer-handler-staged-legacy": legacy_staged,
        "offer-handler-selected": "host.apply(); host.reschedule(host.next_deadline())",
        "offer-handler-selected-staged": legacy_staged,
        "offer-handler-selected-bad-cadence": "host.apply(); host.reschedule(host.next_deadline())",
        "offer-handler-defer": "host.reschedule(host.offer_expiry_deadline(deadline) + 45)",
        "offer-handler-error": "host.expire_offers(); host.reschedule(deadline)",
        "offer-handler-duplicate": "host.apply(); host.expire_offers()",
        "offer-handler-mixed": "host.prepare_offer_expiry(); host.apply()",
        "offer-handler-early-deadline": "host.reschedule(host.next_deadline())",
        "offer-handler-partial": "host.prepare_offer_expiry(); host.prune_offer_expiry_logs(); "
                                 "host.reschedule(host.offer_expiry_deadline(deadline))",
        "offer-handler-reordered": "host.prepare_offer_expiry(); host.prune_offer_expiry_news()",
    }.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        if name in {"offer-handler-partial", "offer-handler-reordered", "offer-handler-mixed",
                    "offer-handler-staged-legacy", "offer-handler-selected-staged"}:
            manifest["requires"].extend(["mission-expiry-v1", "offer-expiry-effects-v1"])
        if name in {"offer-handler-staged-partial", "offer-handler-staged-duplicate"}:
            manifest["requires"].extend(["mission-expiry-v1", "world-event-handlers-v1",
                                         "pack-board-housekeeping-v2", "pack-event-cadence-v1"])
        if name in {"offer-handler-packed-v1", "offer-handler-flow-failed"}:
            manifest["requires"].extend(["pack-board-housekeeping-v1", "pack-event-cadence-v1"])
        event = "events.offer-expiry"
        declaration = dict(model["behaviors"][event], script="scripts/flow.lua")
        declaration.pop("imports", None)
        declaration.pop("event_effect", None)
        manifest["behaviors"] = {"event": declaration}
        manifest["replacements"] = {f"hacker-elite:{event}": "event"}
        if name in legacy_flows:
            target = "missions.board-housekeeping-legacy-flow"
            flow = dict(model["behaviors"][target], script="scripts/legacy-housekeeping.lua")
            flow.pop("imports", None)
            manifest["requires"].extend(["mission-expiry-v1", "legacy-board-housekeeping-v1"])
            manifest["behaviors"]["legacy-housekeeping"] = flow
            manifest["replacements"][f"hacker-elite:{target}"] = "legacy-housekeeping"
            (folder / flow["script"]).write_text(
                f"return {{run = function() {legacy_flows[name]}; return nil end}}", encoding="utf-8")
        if name in {"offer-handler-named-only", "offer-handler-invalid-binding"}:
            target = "world.offer-expiry-compatibility"
            manifest["behaviors"]["compatibility"] = dict(model["behaviors"][target], script="scripts/compatibility.lua")
            manifest["replacements"][f"hacker-elite:{target}"] = "compatibility"
            binding = ('host.bind("offer-expiry", false)' if name == "offer-handler-named-only"
                       else 'host.bind("offer-expiry-staged", true)')
            (folder / "scripts/compatibility.lua").write_text(
                'return {bind = function(owner, event)\n'
                '  if owner == "hacker-elite" and event == "offer-expiry" then\n'
                f'    {binding}\n'
                '  end\n  return nil\nend}\n', encoding="utf-8")
        if name.startswith("offer-handler-selected"):
            target = "missions.expiry-compatibility-rule"
            manifest["requires"].extend(["offer-expiry-rule-selector-v1", "world-housekeeping-v1"])
            if "mission-expiry-v1" not in manifest["requires"]:
                manifest["requires"].append("mission-expiry-v1")
            manifest["behaviors"]["selector"] = dict(model["behaviors"][target], script="scripts/selector.lua")
            manifest["replacements"][f"hacker-elite:{target}"] = "selector"
            manifest["behaviors"]["expiry"] = dict(model["behaviors"]["missions.expire"], script="scripts/expiry.lua")
            rule = manifest["id"] + ":expiry"
            (folder / "scripts/selector.lua").write_text(
                f'return {{select = function() host.bind("{rule}"); return nil end}}', encoding="utf-8")
            cadence = "date" if name.endswith("bad-cadence") else "date + 17"
            script = expiry_script(
                "host.expire_logs(now - 86400); host.expire_news(now - 86400, false); "
                "host.remove(host.offer_id(1)); return nil",
                cadence,
            )
            (folder / "scripts/expiry.lua").write_text(script, encoding="utf-8")
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/flow.lua").write_text(
            'return {accepts=function(payload) return payload=="" end,'
            f'dispatch=function(_, deadline) {body}; return nil end}}', encoding="utf-8")

    log_expiry = "host.expire_logs(now - 40 * 86400)\n"
    news_expiry = "host.expire_news(now - 30 * 86400, true)\n"
    upkeep = log_expiry + news_expiry
    native_offers_and_news = news_expiry + remove_old_offers(30 * 86400)
    native = log_expiry + native_offers_and_news
    custom = """
host.expire_logs(now - 86400)
for index = host.news_count(), 1, -1 do
    if host.news_date(index) < now - 2 * 86400 then host.remove_news(index) end
end
""" + remove_old_offers(5, first=1)
    live = '''return {
file_completed=function()return "declined" end,money_transferred=function() return "declined" end,computer_hacked=function()return "declined" end,
initialize=function() return nil end,
generate=function(date,rank,connected)
  host.random(0,99)
  host.bank_resize(2,64)
  local id=host.file_offer(1,1,2,"New live file",1,0,0,2,777+rank,0,0,date,
    "hacker-elite:world.company.name", "hacker-elite:missions.theft.description.rival",
    "org.example.expiry:public", "org.example.expiry:details")
  host.offer_text(id,"employer","company",host.company_name(1))
  host.offer_move(id,1)
  return nil
end,
next_deadline=function(date,initial) return initial and date or date+604800 end
}'''
    default_expiry = expiry_script(native + "return nil")

    folder = root / "offer-handler-registered"
    manifest = gameplay_pack(folder)
    manifest["dependencies"] = {"hacker-elite": model["version"]}
    manifest["requires"].extend(["mission-expiry-v1", "world-housekeeping-v1", "world-event-handlers-v1",
                                 "pack-board-housekeeping-v2", "pack-board-housekeeping-v3", "pack-event-cadence-v1"])
    handler = dict(model["behaviors"]["events.offer-expiry"], script="scripts/flow.lua")
    handler.pop("event_effect")
    handler.pop("imports", None)
    manifest["behaviors"] = {
        "event": handler,
        "events.registered": dict(handler, event_effect="board-housekeeping"),
        "events.unregistered": dict(handler),
        "expiry": dict(model["behaviors"]["missions.expire"], script="scripts/expiry.lua"),
    }
    manifest["replacements"] = {"hacker-elite:events.offer-expiry": "event"}
    write_json(folder / "manifest.json", manifest)
    (folder / "scripts/expiry.lua").write_text(default_expiry, encoding="utf-8")
    (folder / "scripts/flow.lua").write_text("""
local rule = "org.example.flow:expiry"
return {
    accepts = function(payload) return payload == "" end,
    dispatch = function()
        host.prepare_board_housekeeping(rule)
        host.prune_offer_expiry_logs()
        host.prune_offer_expiry_news()
        host.remove_expired_offers()
        host.reschedule(host.event_deadline(rule))
        return nil
    end,
}
""", encoding="utf-8")

    selected_logs = """
for index = 1, host.log_bank_count() do
    if host.log_bank_address(index) == "10.20.30.41" then
        host.expire_log_bank(index, now - 40 * 86400)
    end
end
"""
    for kind, feature, arguments, selected_body, invalid_body in (
        ("log", "world-log-bank-retention-v1", "cutoff", selected_logs.replace("now - 40 * 86400", "cutoff"),
         "host.expire_log_bank(1, cutoff); host.expire_log_bank(1, cutoff)"),
        ("news", "world-news-retention-v1", "cutoff, keep_first", """assert(keep_first)
    for index = host.news_count(), 2, -1 do
        if host.news_date(index) <= cutoff then host.remove_news(index) end
    end""", "host.remove_news(2); host.remove_news(2)"),
    ):
        retention = "missions.log-bank-retention" if kind == "log" else "missions.news-retention"
        for label, body in (("selected", selected_body), ("rejected", invalid_body)):
            name = f"{label}-{kind}-retention"
            folder = root / name
            pack = gameplay_pack(folder)
            pack["id"] = f"org.example.{name}"
            pack["dependencies"] = {"hacker-elite": model["version"]}
            pack["requires"].append(feature)
            pack["behaviors"] = {"retention": dict(model["behaviors"][retention], script="scripts/retention.lua")}
            pack["replacements"] = {f"hacker-elite:{retention}": "retention"}
            write_json(folder / "manifest.json", pack)
            (folder / "scripts/retention.lua").write_text(
                f"return {{expire = function({arguments})\n    {body}\n    return nil\nend}}\n", encoding="utf-8")

    for label in ("selected", "rejected"):
        name = f"{label}-both-retention"
        folder = root / name
        pack = gameplay_pack(folder)
        pack["id"] = f"org.example.{name}"
        pack["dependencies"] = {"hacker-elite": model["version"]}
        pack["requires"].extend(["mission-expiry-v1", "world-housekeeping-v1", "board-retention-selection-v1",
                                 "world-log-bank-retention-v1", "world-news-retention-v1"])
        pack["behaviors"] = {
            key: dict(model["behaviors"][target], script=f"scripts/{key}.lua")
            for key, target in (("selection", "missions.retention-policy"), ("logs", "missions.log-bank-retention"),
                                ("news", "missions.news-retention"))
        }
        pack["replacements"] = {"hacker-elite:missions.retention-policy": "selection"}
        write_json(folder / "manifest.json", pack)
        owner = pack["id"]
        (folder / "scripts/selection.lua").write_text(f"""
local function select()
    host.bind("{owner}:logs", "{owner}:news")
    return nil
end
return {{select = select}}
""", encoding="utf-8")
        shutil.copyfile(root / "selected-log-retention/scripts/retention.lua", folder / "scripts/logs.lua")
        shutil.copyfile(root / f"{label}-news-retention/scripts/retention.lua", folder / "scripts/news.lua")

    log_variants = {
        'selected-logs': expiry_script(selected_logs + native_offers_and_news + "return nil"),
        'invalid-log-index': expiry_script('host.expire_log_bank(host.log_bank_count() + 1, now); return nil'),
        'duplicate-log-index': expiry_script('host.expire_log_bank(1, now); host.expire_log_bank(1, now); return nil'),
        'mixed-log-selection': expiry_script('host.expire_logs(now); host.expire_log_bank(1, now); return nil'),
        'mixed-log-bulk': expiry_script('host.expire_log_bank(1, now); host.expire_logs(now); return nil'),
    }
    variants = {
        **log_variants,
        'custom': expiry_script(custom + "return nil", "initial and date or date + 7"),
        'silent': expiry_script('return nil'),
        'late-error': expiry_script('host.remove(host.offer_id(1)); error("late expiry failure")'),
        'duplicate': expiry_script('host.remove(host.offer_id(1)); host.remove(host.offer_id(1)); return nil'),
        'assigned': expiry_script('host.remove(1); return nil'),
        'bad-index': expiry_script('host.offer_date(0); return nil'),
        'module-host': expiry_script('return nil', prefix='host.offer_count()'),
        'budget': expiry_script('while true do end'),
        'wrong': expiry_script('return true'),
        'cadence-error': expiry_script('return nil', 'date'),
        'cadence-large': expiry_script('return nil', 'initial and date or 4294967296'),
        'feature': default_expiry, 'signature': default_expiry, 'schema': default_expiry,
        'joint': default_expiry,
        'joint-legacy': default_expiry,
        'joint-flow-incomplete': default_expiry,
        'joint-flow-failed': default_expiry,
        'joint-staged-compat': default_expiry,
        'joint-selected-compat': default_expiry,
        'joint-v1-selected-compat': default_expiry,
        'joint-compat-contact-error': default_expiry,
        'joint-incomplete': default_expiry,
        'joint-contact-error': default_expiry,
        'joint-generation-error': default_expiry,
        'joint-error': expiry_script('host.remove_news(2); error("late expiry failure")'),
        'joint-cadence-error': expiry_script(native + 'return nil', 'date'),
        'duplicate-logs': expiry_script(upkeep + 'host.expire_logs(now); return nil'),
        'duplicate-news': expiry_script(upkeep + 'host.expire_news(now, false); return nil'),
        'duplicate-news-index': expiry_script('host.remove_news(1); host.remove_news(1); return nil'),
        'invalid-news-index': expiry_script('host.remove_news(host.news_count() + 1); return nil'),
        'mixed-news-selection': expiry_script('host.expire_news(now, false); host.remove_news(1); return nil'),
    }
    for name, source in variants.items():
        folder = root / name
        (folder / 'scripts').mkdir(parents=True)
        (folder / 'locales').mkdir()
        declaration = copy.deepcopy(model['behaviors']['missions.expire'])
        declaration['script'] = 'scripts/expiry.lua'
        behaviors = {'expiry': declaration}
        replacements = {'hacker-elite:missions.expire': 'expiry'}
        requires = ['catalogs-v1', 'messageformat-v1', 'behaviors-v1', 'mission-expiry-v1']
        selects_news = name in {'custom', 'joint-error', 'duplicate-news-index', 'invalid-news-index',
                                'mixed-news-selection'}
        if selects_news or name in log_variants or name.startswith(('joint', 'duplicate-')):
            requires.append('world-housekeeping-v1')
        if selects_news:
            requires.append('world-news-selection-v1')
        if name in log_variants:
            requires.append('world-log-selection-v1')
        if name == 'custom':
            event = 'events.offer-expiry'
            requires.extend(['world-event-handlers-v1', 'pack-board-housekeeping-v2', 'pack-event-cadence-v1'])
            behaviors['event'] = dict(model['behaviors'][event], script='scripts/event.lua')
            behaviors['event'].pop('imports', None)
            behaviors['event'].pop('event_effect', None)
            replacements['hacker-elite:' + event] = 'event'
            (folder / 'scripts/event.lua').write_text("""
return {
    accepts = function(payload) return payload == "" end,
    dispatch = function()
        host.prepare_board_housekeeping("org.example.expiry:expiry")
        host.remove_expired_offers()
        host.prune_offer_expiry_news()
        host.prune_offer_expiry_logs()
        host.reschedule(host.event_deadline("missions.expire"))
        return nil
    end,
}
""", encoding='utf-8')
        if name.startswith('joint'):
            generate = copy.deepcopy(model['behaviors']['missions.generate'])
            generate['script'] = 'scripts/generate.lua'
            (folder / generate['script']).write_text(live)
            behaviors['generate'] = generate
            requires.append('mission-generation-v15')
            if name in {'joint-error', 'joint-cadence-error'}:
                replacements['hacker-elite:missions.generate'] = 'generate'
            else:
                event = 'events.mission-generation'
                requires.append('pack-event-cadence-v1')
                behaviors['generation-event'] = dict(model['behaviors'][event], script='scripts/generation-event.lua')
                behaviors['generation-event'].pop('imports', None)
                behaviors['generation-event'].pop('event_effect', None)
                replacements['hacker-elite:' + event] = 'generation-event'
                generation = '"org.example.expiry:generate"'
                reschedule = f'host.reschedule(host.event_deadline({generation})); return nil'
                selected_compat = name in {
                    'joint-selected-compat', 'joint-v1-selected-compat', 'joint-compat-contact-error',
                }
                if name == 'joint-staged-compat' or (selected_compat and name != 'joint-v1-selected-compat'):
                    requires.append('mission-generation-effects-v1')
                    if not selected_compat:
                        replacements['hacker-elite:missions.generate'] = 'generate'
                    begin = 'host.prepare_mission_generation(); host.complete_mission_generation(); '
                    finish = 'host.reschedule(host.next_deadline()); return nil'
                elif name in {'joint-legacy', 'joint-generation-error', 'joint-v1-selected-compat',
                              'joint-flow-incomplete', 'joint-flow-failed'}:
                    requires.append('pack-mission-offer-effects-v1')
                    begin = f'host.apply_mission_offer_generation({generation}); '
                    finish = 'error("Rejected named generation after staging")' if name.endswith('error') else reschedule
                else:
                    requires.extend(['world-event-handlers-v1', 'pack-mission-offer-effects-v2'])
                    begin = f'host.prepare_mission_offers({generation}); '
                    if name != 'joint-incomplete':
                        begin += 'host.capture_offer_contacts("org.example.expiry:offer-contacts"); '
                    finish = reschedule
                if name in {'joint-flow-incomplete', 'joint-flow-failed'}:
                    target = 'missions.offer-generation-legacy-flow'
                    flow = dict(model['behaviors'][target], script='scripts/legacy-generation.lua')
                    flow.pop('imports', None)
                    requires.append('legacy-mission-offer-flow-v1')
                    behaviors['legacy-generation'] = flow
                    replacements[f'hacker-elite:{target}'] = 'legacy-generation'
                    effects = 'host.prepare_mission_offers()'
                    if name == 'joint-flow-failed':
                        effects += '; host.capture_offer_contacts(); while true do end'
                    (folder / flow['script']).write_text(
                        f'return {{run=function() {effects}; return nil end}}', encoding='utf-8')
                if name in {'joint', 'joint-incomplete', 'joint-contact-error'} or selected_compat:
                    requires.extend(['mission-contact-facts-v2', 'optional-exports-v1'])
                    behaviors['offer-contacts'] = dict(model['behaviors']['missions.contact-facts'],
                                                      script='scripts/contacts.lua')
                    outcome = 'error("Rejected Contact terms")' if name.endswith('error') else 'return true'
                    (folder / 'scripts/contacts.lua').write_text("""
return {
    prepare = function(count)
        for index = 1, count do
            if host.candidate_source(index) == "offer" and host.candidate_text(index, "file") == "New live file" then
                host.prepare_mission(index)
            end
        end
        return nil
    end,
    convictions = function() error("Unexpected history request") end,
    mission = function()
        assert(host.mission_integer("payment") == 779)
        host.terms(987, "org.example.expiry:contact-answer", "", "")
        """ + outcome + """
    end,
}
""", encoding='utf-8')
                if selected_compat:
                    target = 'missions.offer-compatibility-rules'
                    requires.append('offer-compatibility-rules-v1')
                    behaviors['compatibility'] = dict(model['behaviors'][target], script='scripts/compatibility.lua')
                    replacements[f'hacker-elite:{target}'] = 'compatibility'
                    chosen_generation = '"missions.generate"' if name == 'joint-v1-selected-compat' else generation
                    (folder / 'scripts/compatibility.lua').write_text(
                        f'return {{select = function() host.bind({chosen_generation}, '
                        '"org.example.expiry:offer-contacts"); return nil end}', encoding='utf-8')
                (folder / 'scripts/generation-event.lua').write_text(
                    'return {accepts=function(payload) return payload=="" end, '
                    'dispatch=function() ' + begin + finish + ' end}', encoding='utf-8')
        if name == 'feature':
            requires.remove('mission-expiry-v1')
        if name == 'signature':
            declaration['exports']['expire']['arguments'] = []
        if name == 'schema':
            declaration['state_schema'] = 1
        manifest = {'format_version': 1, 'id': 'org.example.expiry', 'version': '1.0.0',
                    'title': 'Synthetic mission expiry replacement', 'requires': requires,
                    'default_locale': 'en', 'catalogs': {'en': 'locales/en.json'},
                    'dependencies': {'hacker-elite': model['version']}, 'script_api': 1, 'lua': '5.5',
                    'behaviors': behaviors, 'replacements': replacements,
                    'provenance': {'author': 'Hacker Elite contributors', 'license': 'GPL-3.0-or-later',
                                   'source': 'Synthetic expiry and interleaved-event checks.'}}
        (folder / 'manifest.json').write_text(json.dumps(manifest))
        (folder / 'scripts/expiry.lua').write_text(source)
        (folder / 'locales/en.json').write_text(json.dumps({'format_version': 1, 'locale': 'en', 'messages': {
            'public': 'Live terms', 'contact-answer': 'The replacement Contact approved these terms.',
            'details': {'format': 'icu-mf1', 'text': 'Send {target_file} to {contact}.',
            'arguments': {'target_file': 'string', 'contact': 'string'}}}}))

    registered = root / "joint-registration"
    shutil.copytree(root / "joint", registered)
    manifest = json.loads((registered / "manifest.json").read_text(encoding="utf-8"))
    manifest["requires"].append("pack-mission-offer-effects-v3")
    handler = manifest["behaviors"]["generation-event"]
    manifest["behaviors"]["events.registered"] = dict(handler, event_effect="mission-offer-generation")
    manifest["behaviors"]["events.unregistered"] = dict(handler)
    write_json(registered / "manifest.json", manifest)


if __name__ == '__main__':
    binary, data, base = (Path(value).resolve() for value in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='hacker élite expiry ') as temporary:
        root = Path(temporary)
        fixtures(root, base)
        scenarios = Path(__file__).parent / "lua/scenarios"
        for name in ["assignment_deadline.lua", "board_housekeeping.lua", "scheduled_offer.lua"]:
            (root / name).write_bytes((scenarios / name).read_bytes())
        modes = [['--prepare']] + [['--resume', name, str(stage)] for stage in [1, 2] for name in ['default', 'custom']]
        for mode in modes:
            result = subprocess.run([str(binary), str(data), str(base), str(root), *mode], capture_output=True,
                                    text=True, check=False, timeout=90)
            assert 'expiry-private-key' not in result.stdout + result.stderr
            assert result.returncode == 0, result.stderr
            print(result.stdout, end='')
