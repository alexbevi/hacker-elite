# SPDX-License-Identifier: GPL-3.0-or-later

import copy
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from desktop_assets import desktop_assets
from gateway_boot import fixtures as boot_fixtures
from gateway_connection import fixtures as connection_fixtures
from tiff_probe import tiff
from gateway_fixture import write_gateway_catalog
from gameplay_pack_fixture import behavior_script, gameplay_pack
from catalog_fixture import write_json
from view_fixture import view_pack


def fixtures(root, base):
    connection_fixtures(root, base)
    desktop_assets(root)
    write_gateway_catalog(root)
    (root / "data").mkdir(exist_ok=True)
    (root / "data/companya.txt").write_text(''.join(f'Prefix{i}\n' for i in range(64)) + 'DiscardedFinalToken\n')
    (root / "data/companyb.txt").write_text('Research\nSystems\nDiscardedFinalToken\n')
    (root / "data/wordlist.txt").write_text('alpha\nbravo\ncharlie\n' * 1250)
    (root / "data/fornames.txt").write_text('Ada\nRobin\nDiscardedFinalToken\n')
    (root / "data/surnames.txt").write_text(''.join(f'Surname{i}\n' for i in range(160)) + 'DiscardedFinalToken\n')
    (root / "data/agentaliases.txt").write_text(''.join(f'Alias{i}\n' for i in range(80)) + 'DiscardedFinalToken\n')
    boot_fixtures(root / "boot-fixtures")
    route = view_pack(root / "boot-fixtures", "0.1.0", "hold-connected-destination", "onboarding-destination")
    (route / "layout.lua").write_text("""return {handle = function(entry, checkpoint, connection_event)
  if checkpoint == "selected" then return "explanation" end
  assert(checkpoint == "connected" and entry == "resume")
  if connection_event == "complete" then return "stay" end
  return "session"
end}
""", encoding="utf-8")
    route = view_pack(root / "boot-fixtures", "0.1.0", "deferred-session-destination", "session-destination")
    (route / "layout.lua").write_text("""return {handle = function(boot_complete, resuming, retrying)
  if boot_complete then
    assert(resuming)
    return retrying and "desktop" or "boot"
  end
  assert(not resuming)
  return retrying and "boot" or "stay"
end}
""", encoding="utf-8")
    model = json.loads((base / "manifest.json").read_text())
    feedback = view_pack(root / "boot-fixtures", model["version"], "opening-feedback", "session-opening-feedback")
    (feedback / "layout.lua").write_text('''return {handle = function(source, phase, storage, record, script, cleanup)
  assert(record == "" and script == "" and not cleanup)
  if source == "login" then
    assert(phase == "session" and storage == "not-regular")
    return "prepare_desktop"
  end
  assert(source == "gateway" and phase == "resources" and storage == "")
  return "prepare_boot"
end}
''', encoding="utf-8")
    invalid = view_pack(root / "boot-fixtures", model["version"], "invalid-opening-feedback", "session-opening-feedback")
    (invalid / "layout.lua").write_text('return {handle = function() return "unsupported" end}\n', encoding="utf-8")
    for name, target, feature, local_id, script in (
        ("opening-no-public-connection", "world.opening-public-connection", "opening-public-connection-v1", "connection",
         "return {connect = function() return false end}"),
        ("checkpoint-disconnect-only", "session.opening-route-handoff", "opening-route-handoff-v1", "handoff",
         'return {close = function(entry) return entry == "connected-checkpoint" end}'),
        ("opening-sweep-first", "session.opening-menu-update", "opening-menu-update-v1", "update",
         'return {order = function() return "sweep clock" end}'),
        ("late-world-plot-first", "session.late-world-opening", "late-world-opening-v1", "prepare",
         "return {prepare = function() host.create_plot_companies(); host.import_mounted_lans(); "
         "host.prepare_log_banks(); return nil end}"),
        ("late-world-duplicate", "session.late-world-opening", "late-world-opening-v1", "prepare",
         "return {prepare = function() host.import_mounted_lans(); host.import_mounted_lans(); return nil end}"),
        ("opening-schedule-too-early", "session.opening-schedule", "opening-schedule-flow-v1", "prepare",
         "return {prepare = function(campaign) assert(campaign); host.prepare_interest_deadline(); "
         "host.prepare_campaign(); host.prepare_notifications(); return nil end}"),
        ("opening-register-too-early", "session.opening-finalization", "opening-finalization-v1", "finish",
         "return {finish = function(checkpoint) assert(checkpoint); host.warm_up(); host.register_player(); return nil end}"),
        ("opening-history-too-early", "session.opening-actors", "opening-actors-v1", "prepare",
         "return {prepare = function() host.prepare_connections(); return nil end}"),
        ("opening-offers-too-early", "session.opening-missions", "opening-missions-v1", "prepare",
         "return {prepare = function() host.generate_initial_offers(); return nil end}"),
        ("new-world-schedule-too-early", "session.new-world", "new-session-world-v1", "prepare",
         "return {prepare = function() host.prepare_schedule(); return nil end}"),
    ):
        pack = root / "boot-fixtures" / name
        manifest = gameplay_pack(pack)
        manifest["id"] = name
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        manifest["requires"].append(feature)
        manifest["behaviors"] = {local_id: dict(model["behaviors"][target], script="scripts/flow.lua")}
        manifest["replacements"] = {f"hacker-elite:{target}": local_id}
        write_json(pack / "manifest.json", manifest)
        (pack / "scripts/flow.lua").write_text(script, encoding="utf-8")
    name = "opening-rejected-sweep"
    pack = root / "boot-fixtures" / name
    manifest = gameplay_pack(pack)
    manifest["id"] = name
    manifest["dependencies"] = {"hacker-elite": model["version"]}
    manifest["requires"].append("opening-sweep-selection-v1")
    selector = "world.opening-sweep-selector"
    manifest["behaviors"] = {
        "selection": dict(model["behaviors"][selector], script="scripts/select.lua"),
        "sweep": dict(model["behaviors"]["world.opening-sweep"], script="scripts/sweep.lua"),
    }
    manifest["replacements"] = {f"hacker-elite:{selector}": "selection"}
    write_json(pack / "manifest.json", manifest)
    (pack / "scripts/select.lua").write_text(
        f'return {{select = function() host.bind("{name}:sweep"); return nil end}}', encoding="utf-8")
    (pack / "scripts/sweep.lua").write_text(
        'return {sweep = function() host.computer_activity(); host.dispatch_due_events(); error("reject warm-up") end}',
        encoding="utf-8")

    name = "population-skips-public-connection"
    pack = root / "boot-fixtures" / name
    manifest = gameplay_pack(pack)
    manifest["id"] = name
    manifest["dependencies"] = {"hacker-elite": model["version"]}
    manifest["requires"] += [
        "world-population-v3", "fixed-world-opening-v1", "record-opening-v1", "opening-registration-v1",
        "financial-opening-v1", "computer-revelation-v1", "internal-services-v1", "company-world-v1",
        "company-stock-v1", "company-mainframe-creation-v1", "company-lan-creation-v1",
        "opening-fixed-services-v1", "opening-gateway-phase-v1", "opening-public-route-v1",
    ]
    population = model["behaviors"]["world.population"]
    script = (base / population["script"]).read_text(encoding="utf-8")
    connection_step = "    if host.open_public_connection then host.open_public_connection() end\n"
    assert script.count(connection_step) == 1
    manifest["behaviors"] = {"population": dict(population, script="scripts/flow.lua")}
    manifest["replacements"] = {"hacker-elite:world.population": "population"}
    write_json(pack / "manifest.json", manifest)
    (pack / "scripts/flow.lua").write_text(script.replace(connection_step, ""), encoding="utf-8")
    for name, register in {
        "registration-rank-first": "host.set_rank(); host.open_account(); host.deliver()",
        "registration-duplicate-delivery": "host.open_account(); host.set_rank(); host.deliver(); host.deliver()",
    }.items():
        pack = root / "boot-fixtures" / name
        manifest = gameplay_pack(pack)
        manifest["id"] = name
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        manifest["requires"].append("opening-registration-flow-v1")
        target = "session.registration-flow"
        manifest["behaviors"] = {"flow": dict(model["behaviors"][target], script="scripts/flow.lua")}
        manifest["replacements"] = {f"hacker-elite:{target}": "flow"}
        write_json(pack / "manifest.json", manifest)
        (pack / "scripts/flow.lua").write_text(
            f"return {{register = function(pending) assert(pending); {register}; return nil end}}", encoding="utf-8")
    budget_pack = root / "boot-fixtures/startup-budget"
    manifest = gameplay_pack(budget_pack)
    manifest["dependencies"] = {"hacker-elite": model["version"]}
    manifest["requires"].append("initialized-computers-v3")
    declaration = copy.deepcopy(model["behaviors"]["world.initialized-computers"])
    declaration["script"] = "scripts/flow.lua"
    declaration["limits"]["instructions"] = 10000
    manifest["behaviors"] = {"startup": declaration}
    manifest["replacements"] = {"hacker-elite:world.initialized-computers": "startup"}
    write_json(budget_pack / "manifest.json", manifest)
    (budget_pack / "scripts/flow.lua").write_text('return {password_challenges=function(n)return nil end,administration_cypher=function() return 300 end,initialize=function(n) while true do end end}')
    date_pack = root / "boot-fixtures/date-only"
    manifest = gameplay_pack(date_pack)
    manifest["dependencies"] = {"hacker-elite": model["version"]}
    manifest["requires"].append("session-start-date-v1")
    manifest["behaviors"] = {
        "date": {
            "script": "scripts/flow.lua",
            "exports": {"choose": model["behaviors"]["session.start-date"]["exports"]["choose"]},
            "state_schema": None,
        },
    }
    manifest["replacements"] = {"hacker-elite:session.start-date": "date"}
    write_json(date_pack / "manifest.json", manifest)
    (date_pack / "scripts/flow.lua").write_text(
        "return {choose=function() return host.date(2010,3,24,0,0,0) end}"
    )
    inquiry_pack = root / "boot-fixtures/inquiry-at-cutover"
    manifest = gameplay_pack(inquiry_pack)
    manifest["dependencies"] = {"hacker-elite": model["version"]}
    manifest["requires"].append("plot-opening-v1")
    declaration = copy.deepcopy(model["behaviors"]["world.plot-opening"])
    declaration["script"] = "scripts/flow.lua"
    manifest["behaviors"] = {"inquiry": declaration}
    manifest["replacements"] = {"hacker-elite:world.plot-opening": "inquiry"}
    write_json(inquiry_pack / "manifest.json", manifest)
    (inquiry_pack / "scripts/flow.lua").write_text("""return {initialize=function()
    host.revelation_version(0.2)
    -- Keep the deadline draw and set the event at the calendar's exit boundary.
    host.random(0, 11)
    host.schedule_scene_two(host.date(2010, 3, 24, 0))
    return nil
end}""")
    initial_offer_fixtures(root, model)
    report_pack = root / "boot-fixtures/report-entries"
    report = gameplay_pack(report_pack)
    report["id"] = "org.example.report-entries"
    report["dependencies"] = {"hacker-elite": model["version"]}
    report["requires"].extend(("plot-scene-v34", "campaign-version-report-v1", "version-report-entries-v1"))
    report["behaviors"] = {"scene": dict(model["behaviors"]["world.plot-scene"], script="scripts/flow.lua")}
    report["replacements"] = {"hacker-elite:world.plot-scene": "scene"}
    write_json(report_pack / "manifest.json", report)
    (report_pack / "scripts/flow.lua").write_text("""return {run = function(_, act, scene)
  assert(act == 3 and scene == 2)
  host.version_report_row("faith", "hacker-elite:remote.internal.versions.faith")
  local site = host.campaign_computer_address("Uplink Internal Services System")
  local entries = host.version_report_entries()
  assert(host.publish_version_report(site, entries == 4 and 0x100000000 or entries + 2))
  return nil
end}""", encoding="utf-8")
    custom_start = root / "boot-fixtures/custom-opening-deadlines"
    manifest = gameplay_pack(custom_start)
    manifest["id"] = "org.example.opening-deadlines"
    manifest["dependencies"] = {"hacker-elite": model["version"]}
    manifest["requires"] += ["plot-opening-v4", "campaign-program-versions-v1", "campaign-state-v1", "plot-scene-admission-v1", "plot-scene-v34", "campaign-version-report-v1"]
    for name in ("world.plot-opening", "world.plot-scene", "world.plot-scene-admission"):
        declaration = copy.deepcopy(model["behaviors"][name])
        declaration["script"] = "scripts/flow.lua"
        manifest["behaviors"][name] = declaration
        manifest["replacements"]["hacker-elite:" + name] = name
    del manifest["behaviors"]["sample.flow"]
    write_json(custom_start / "manifest.json", manifest)
    (custom_start / "scripts/flow.lua").write_text("""return {
    initialize=function()
        host.set_campaign_program_version("survey", 2.5)
        if host.campaign_state_get("skip", 0) ~= 0 then return nil end
        local deadline = host.date(2010, 3, 26, 7)
        host.schedule_scene(deadline + 60, 8, 3)
        host.schedule_scene(deadline, 7, 4)
        return nil
    end,
    admits=function(act, scene) return act == 7 and scene == 4 end,
    run=function(date, act, scene)
        assert(act == 7 and scene == 4)
        assert(host.campaign_program_version("survey") == 2.5)
        host.set_campaign_program_version("survey", 3.25)
        host.version_report_row("survey", "org.example.opening-deadlines:sample.text")
        assert(host.publish_version_report(host.campaign_computer_address("Uplink Internal Services System")))
        host.campaign_state_set("scene-ran", date)
        return nil
    end
}""")
    scene_pack = root / "boot-fixtures/opening-scene"
    manifest = gameplay_pack(scene_pack)
    manifest["id"] = "org.example.opening-scene"
    manifest["dependencies"] = {"hacker-elite": model["version"]}
    manifest["requires"].extend(("plot-scene-v4", "plot-site-visit-v1"))
    scene = copy.deepcopy(model["behaviors"]["world.plot-scene"])
    scene["script"] = "scripts/flow.lua"
    visit = copy.deepcopy(model["behaviors"]["world.plot-site-visit"])
    visit["script"] = scene["script"]
    manifest["behaviors"] = {"scene": scene, "visit": visit}
    manifest["replacements"] = {
        "hacker-elite:world.plot-scene": "scene",
        "hacker-elite:world.plot-site-visit": "visit",
    }
    write_json(scene_pack / "manifest.json", manifest)
    write_json(scene_pack / "locales/en.json", {"format_version": 1, "locale": "en", "messages": {
        "audit-headline": "Relay audit begins",
        "audit-body": "An auditor is reviewing archived equipment records.",
        "report-headline": "Relay audit report filed",
    }})
    (scene_pack / scene["script"]).write_text('''return {run=function(date, act, scene)
    if act == 1 and scene == 2 then
        local auditor
        for index = 1, host.agent_count() do
            if host.agent_status(index) == 0 then
                auditor = index
                break
            end
        end
        assert(auditor, "No active auditor candidate")
        host.remember_agent("relay-auditor", auditor)
        host.protect_agent_home(auditor, "audit-code", 59, 48)
        host.news(1, "org.example.opening-scene:audit-headline", "org.example.opening-scene:audit-body")
        host.schedule_scene(date + 600, 32, 1)
    elseif act == 32 and scene == 1 then
        assert(host.remembered_agent("relay-auditor") > 0)
        host.news(1, "org.example.opening-scene:report-headline", "org.example.opening-scene:audit-body")
    else
        error("Unexpected opening scene")
    end
    return nil
end, visits=function(company) return company == "Uplink" end}''')
    shutil.copytree(Path(__file__).with_name("fixtures") / "rule-packs/org.example.activity-custom",
                    root / "boot-fixtures/activity-custom")
    for name, version in (("activity-infection-error", 2), ("activity-infection-effects", 4)):
        pack = root / "boot-fixtures" / name
        manifest = gameplay_pack(pack)
        manifest["id"] = "org.example." + name
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        manifest["requires"].append(f"computer-activity-v{version}")
        activity = copy.deepcopy(model["behaviors"]["world.computer-activity"])
        activity.pop("imports", None)
        activity["script"] = "scripts/flow.lua"
        manifest["behaviors"] = {"activity": activity}
        manifest["replacements"] = {"hacker-elite:world.computer-activity": "activity"}
        write_json(pack / "manifest.json", manifest)
        if name == "activity-infection-effects":
            (pack / activity["script"]).write_text('''return {update=function(computers)
    for index = 1, computers do
        if host.running(index) and host.infection_age(index) > 180 then
            host.shutdown_infected_effects(index, host.infection_version(index) < 1 and (1 | 16) or 1)
        end
    end
    return nil
end}''')
            continue
        if name == "activity-infection-error":
            (pack / activity["script"]).write_text('''return {update=function(computers)
    for index = 1, computers do
        if host.running(index) and host.infection_age(index) > 180 then
            host.shutdown_infected(index)
            error("late infection failure")
        end
    end
    return nil
end}''')
    for name in ('ordered-shutdown', 'ordered-shutdown-error'):
        pack = root / 'boot-fixtures' / name
        manifest = gameplay_pack(pack)
        manifest['id'] = 'org.example.' + name
        manifest['dependencies'] = {'hacker-elite': model['version']}
        manifest['requires'] += ['computer-shutdown-order-v2', 'plot-recovery-v2']
        manifest['behaviors'] = {}
        for target, script in [('world.computer-activity', 'sweep'), ('world.plot-recovery', 'recovery')]:
            declaration = copy.deepcopy(model['behaviors'][target])
            declaration.pop("imports", None)
            declaration['script'] = f'scripts/{script}.lua'
            manifest['behaviors'][script] = declaration
            manifest['replacements']['hacker-elite:' + target] = script
        write_json(pack / 'manifest.json', manifest)
        write_json(pack / 'locales/en.json', {'format_version': 1, 'locale': 'en', 'messages': {
            'recovery-headline': 'Field station offline', 'recovery-body': 'The field station has been isolated.'}})
        end_sweep = 'error("late ordered shutdown failure")' if name.endswith('-error') else 'return nil'
        (pack / 'scripts/sweep.lua').write_text('''return {update=function(computers)
    for index = 1, computers do
        if host.running(index) and host.infection_age(index) > 180 then
            local sequence = "stop recover untrack format-files clear-logs"
            if host.dialed_address() == host.computer_address(index) then
                sequence = sequence .. " disconnect"
            end
            host.shutdown_infected_in_order(index, sequence)
            host.random(0, 999)
            assert(host.add_log(index, 1, "hacker-elite:access-log.file-access"))
            ''' + end_sweep + '''
        end
    end
    return nil
end}''')
        namespace = manifest['id']
        (pack / 'scripts/recovery.lua').write_text(f'''return {{recover=function(date, address, version, remaining)
    local shutting_down = host.running_shutdown()
    assert(address == "111.402.77.9" and version == 1.25)
    assert(remaining == (shutting_down and 1 or 0))
    local kind = shutting_down and host.random(0, 999999) or 999998
    host.news(kind, "{namespace}:recovery-headline", "{namespace}:recovery-body")
    return nil
end}}''')
    for name, outcome in [('transmission-declined', 'if trace == 2 then host.infect(3) end return nil'),
                          ('transmission-error', 'host.infect(3); error("late transmission failure")')]:
        pack = root / 'boot-fixtures' / name
        manifest = gameplay_pack(pack)
        manifest['id'] = 'org.example.' + name
        manifest['dependencies'] = {'hacker-elite': model['version']}
        manifest['requires'].append('plot-transmission-v1')
        declaration = copy.deepcopy(model['behaviors']['world.plot-transmission'])
        del declaration["exports"]["choose"]
        del declaration["exports"]["spread_facts"]
        del declaration["exports"]["spread"]["optional"]
        declaration['script'] = 'scripts/flow.lua'
        manifest['behaviors'] = {'transmission': declaration}
        manifest['replacements'] = {'hacker-elite:world.plot-transmission': 'transmission'}
        write_json(pack / 'manifest.json', manifest)
        (pack / declaration['script']).write_text('return {spread=function(trace) ' + outcome + ' end}')
    for name, outcome in [('outbreak-observer', 'return nil'),
                          ('outbreak-error', 'error("late outbreak callback failure")')]:
        pack = root / 'boot-fixtures' / name
        manifest = gameplay_pack(pack)
        namespace = 'org.example.' + name
        manifest['id'] = namespace
        manifest['dependencies'] = {'hacker-elite': model['version']}
        manifest['requires'].append('plot-outbreak-v1')
        declaration = copy.deepcopy(model['behaviors']['world.plot-outbreak'])
        declaration['script'] = 'scripts/flow.lua'
        manifest['behaviors'] = {'outbreak': declaration}
        manifest['replacements'] = {'hacker-elite:world.plot-outbreak': 'outbreak'}
        write_json(pack / 'manifest.json', manifest)
        write_json(pack / 'locales/en.json', {'format_version': 1, 'locale': 'en', 'messages': {
            'headline': 'A second field station is affected', 'body': 'The monitors logged a new incident.'}})
        (pack / declaration['script']).write_text(f'''return {{observe=function(date, address, active, attempts)
    assert(address == "10.0.0.2" and active == 2 and (attempts == 1 or attempts == -1))
    local kind = host.random(100, 999)
    host.news(kind, "{namespace}:headline", "{namespace}:body")
    host.schedule_scene(date + 10, 7, 1)
    {outcome}
end}}''')
    pixels = bytes([255, 255, 255]) * (594 * 315)
    for name in ["worldmaplarge_mask_new", "worldmaplarge_mask_defcon"]:
        (root / f"graphics/{name}.tif").write_bytes(tiff(594, 315, 3, pixels))


def initial_offer_fixtures(root, model):
    source = Path(__file__).parent / "lua/scenarios/initial_offer_rules.lua"
    shutil.copyfile(source, root / source.name)
    for fixture, contact, result in (
        ("opening-offer-rules", "org.example.opening-offers:contacts", "return true"),
        ("opening-offer-restore", "org.example.opening-offers:contacts", "return true"),
        ("opening-offer-contact-error", "org.example.opening-offers:contacts", 'error("Opening Contact failed")'),
        ("opening-offer-foreign", "unrelated:contacts", "return true"),
    ):
        pack = root / "boot-fixtures" / fixture
        manifest = gameplay_pack(pack)
        manifest["id"] = "org.example.opening-offers"
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        manifest["requires"] += ["opening-missions-v1", "opening-mission-rules-v1",
                                 "mission-generation-v15", "mission-contact-facts-v1"]
        flow = "session.opening-missions"
        manifest["behaviors"] = {
            "opening": dict(model["behaviors"][flow], script="scripts/flow.lua"),
            "offers": dict(model["behaviors"]["missions.generate"], script="scripts/offers.lua"),
            "contacts": {
                "script": "scripts/contacts.lua",
                "state_schema": None,
                "exports": {
                    "convictions": {"function": "convictions", "arguments": [], "result": "string"},
                    "mission": {"function": "mission", "arguments": [], "result": "boolean"},
                },
            },
        }
        manifest["replacements"] = {} if fixture == "opening-offer-restore" else {f"hacker-elite:{flow}": "opening"}
        write_json(pack / "manifest.json", manifest)
        (pack / "scripts/flow.lua").write_text(f"""
return {{prepare = function(available)
    host.prepare_board()
    if available then host.generate_initial_offers("org.example.opening-offers:offers", "{contact}") end
    return nil
end}}
""", encoding="utf-8")
        (pack / "scripts/offers.lua").write_text("""
local function initialize(date)
    for target = 1, host.computer_count() do
        if host.computer_integer(target, "type") == 2 and host.computer_flag(target, "bank")
                and host.bank_fits(target, 1) then
            local id = host.file_offer(1, 1, target, "Opening survey", 1, 0, 0, 2, 777, 65535, 65535, date,
                "hacker-elite:world.company.name", "hacker-elite:missions.theft.description.rival",
                "hacker-elite:missions.theft.public", "hacker-elite:missions.theft.details")
            local employer = host.company_name(1)
            host.offer_text(id, "employer", "company", employer)
            host.offer_text(id, "details", "employer", employer)
            host.offer_text(id, "details", "location", host.computer_text(target, "name"))
            host.offer_text(id, "details", "address", host.computer_text(target, "address"))
            host.offer_integer(id, "details", "storage", 1)
            host.offer_integer(id, "public-details", "payment", 777)
            host.offer_integer(id, "public-details", "storage", 1)
            host.offer_integer(id, "public-details", "difficulty", 2)
            host.offer_text(id, "public-details", "rank", "65535")
            return nil
        end
    end
    error("Opening survey has no target bank")
end

local function declined() return "declined" end
return {
    initialize = initialize,
    generate = function() error("Opening rules received recurring generation") end,
    next_deadline = function() error("Opening rules received recurring cadence") end,
    computer_hacked = declined,
    file_completed = declined,
    money_transferred = declined,
}
""", encoding="utf-8")
        (pack / "scripts/contacts.lua").write_text(f"""
return {{
    convictions = function() return "" end,
    mission = function()
        if host.mission_text("file") ~= "Opening survey" then return false end
        assert(host.mission_integer("payment") == 777)
        host.terms(809, "", "", "")
        {result}
    end,
}}
""", encoding="utf-8")


def campaign_opening_fixtures(root, model):
    script = Path(__file__).parent / "lua/scenarios/opening_campaign_rule.lua"
    shutil.copyfile(script, root / script.name)
    stock = root / "boot-fixtures/custom-opening-deadlines"
    for fixture, rule in (
        ("selected-campaign-opening", "org.example.opening-deadlines:world.plot-opening"),
        ("selected-campaign-failure", "org.example.opening-deadlines:world.plot-opening"),
        ("foreign-campaign-opening", "unrelated:initializer"),
        ("legacy-selected-campaign-opening", "org.example.opening-deadlines:world.plot-opening"),
        ("legacy-foreign-campaign-opening", "unrelated:initializer"),
    ):
        pack = root / "boot-fixtures" / fixture
        shutil.copytree(stock, pack)
        path = pack / "manifest.json"
        manifest = json.loads(path.read_text())
        manifest["requires"].append("opening-schedule-flow-v1")
        campaign_args = f'"{rule}"'
        if fixture.startswith("legacy-"):
            campaign_args = ""
            manifest["requires"].append("legacy-campaign-initializer-v1")
            selector = "session.legacy-campaign-initializer"
            manifest["behaviors"]["initializer"] = dict(model["behaviors"][selector], script="scripts/initializer.lua")
            manifest["replacements"][f"hacker-elite:{selector}"] = "initializer"
            (pack / "scripts/initializer.lua").write_text(
                f'return {{select = function() host.bind("{rule}"); return nil end}}', encoding="utf-8"
            )
        else:
            manifest["requires"].append("opening-campaign-rule-v1")
        target = "session.opening-schedule"
        del manifest["replacements"]["hacker-elite:world.plot-opening"]
        manifest["behaviors"]["opening"] = dict(model["behaviors"][target], script="scripts/opening.lua")
        manifest["replacements"][f"hacker-elite:{target}"] = "opening"
        (pack / "scripts/opening.lua").write_text(f"""
return {{prepare = function(campaign_available)
    host.prepare_interest_deadline()
    host.prepare_notifications()
    if campaign_available then host.prepare_campaign({campaign_args}) end
    return nil
end}}
""", encoding="utf-8")
        if fixture == "selected-campaign-failure":
            manifest["behaviors"]["world.plot-opening"]["script"] = "scripts/failure.lua"
            (pack / "scripts/failure.lua").write_text("""
return {initialize = function()
    host.set_campaign_program_version("survey", 9)
    host.schedule_scene(host.date(2010, 3, 26, 7), 7, 4)
    error("Campaign initializer rejected after staging")
end}
""", encoding="utf-8")
        write_json(path, manifest)


def legacy_campaign_value_fixtures(root, model):
    script = Path(__file__).parent / "lua/scenarios/legacy_campaign_values.lua"
    shutil.copyfile(script, root / script.name)
    stock = root / "boot-fixtures/inquiry-at-cutover"
    defaults = "host.seed_defaults(0.5, -1)"
    duplicate_defaults = "host.seed_defaults(0.0, 0); host.seed_defaults(0.0, 0)"
    for fixture, values, scene in (
        ("legacy-campaign-defaults", "", ""),
        ("custom-campaign-defaults", defaults, "host.select_scene(1, 3)"),
        ("duplicate-campaign-defaults", duplicate_defaults, ""),
        ("duplicate-legacy-scene", "", "host.select_scene(1, 2); host.select_scene(1, 3)"),
    ):
        pack = root / "boot-fixtures" / fixture
        shutil.copytree(stock, pack)
        (pack / "scripts/flow.lua").write_text("""
return {initialize = function()
    host.revelation_version(0.25)
    local hour = host.random(0, 11)
    host.schedule_scene_two(host.date(2010, 3, 26, hour))
    return nil
end}
""", encoding="utf-8")
        path = pack / "manifest.json"
        manifest = json.loads(path.read_text())
        for suffix, body in (("values", values), ("scene", scene)):
            if not body:
                continue
            name = f"legacy-plot-opening-{suffix}"
            target = f"world.{name}"
            declaration = model["behaviors"][target]
            source = f"scripts/{suffix}.lua"
            manifest["requires"].append(f"{name}-v1")
            manifest["behaviors"][suffix] = dict(declaration, script=source)
            manifest["replacements"][f"hacker-elite:{target}"] = suffix
            (pack / source).write_text(
                f"return {{legacy_{suffix} = function() {body}; return nil end}}", encoding="utf-8"
            )
        write_json(path, manifest)


if __name__ == "__main__":
    contract, data, base = [str(Path(value).resolve()) for value in sys.argv[1:4]]
    scope = sys.argv[4:]
    cases = ("directory-tie", "directory-assignment-notifications", "directory-retirement-notifications",
             "inquiry-tie", "arc-launch-notifications", "arc-ending-tie",
             "grand-tour-journey", "grand-tour-resume", "counterattack-resume",
             "act1-queued-opening-notifications", "act1-opening-inquiry-notifications",
             "act1-inquiry-warning-notifications", "act1-inquiry-report-notifications", "act2-inquiry-closure-notifications",
             "act2-arunmor-launch-notifications", "act2-counteroffer-notifications",
             "act3-incident-notifications", "act3-version-report-notifications",
             "act3-findings-notifications", "act3-investigation-notifications",
             "act4-tracer-notifications", "act4-darwin-notifications", "act4-jury-notifications",
             "act4-infiltration-notifications", "act4-shinyhammer-notifications", "act4-result-notifications",
             "act5-launch-warning-notifications", "act5-outbreak-report-notifications",
             "act5-close-window-notifications", "act6-investigation-notifications")
    if len(scope) == 3 and scope[:2] == ["--campaign", "--case"] and scope[2] in cases:
        scope = ["--" + scope[2]]
    timeouts = {(): 900, ("--authored-lan",): 300, ("--campaign",): 1320, ("--initial-mission-rules",): 120,
                ("--opening-campaign-rule",): 120}
    timeouts.update({("--" + case,): 420 for case in cases})
    if tuple(scope) not in timeouts:
        raise SystemExit(f"Expected CONTRACT DATA BASE [--authored-lan | --initial-mission-rules | --opening-campaign-rule | --campaign [--case {'|'.join(cases)}]]")
    child_env = os.environ.copy()
    capture = []
    resume = None
    checkpoints = (
        ("HE_GRAND_TOUR_FIXTURE", "paid-shiny-hammer", "HE_CAPTURE_PAID_SHINY_HAMMER",
         "--grand-tour-resume", (("--grand-tour-journey",),)),
        ("HE_COUNTERATTACK_FIXTURE", "counterattack-raid", "HE_CAPTURE_COUNTERATTACK_RAID",
         "--counterattack-resume", (("--campaign",), ("--grand-tour-journey",))),
    )
    for variable, directory, capture_flag, resume_case, producer_scopes in checkpoints:
        child_env.pop(capture_flag, None)
        fixture = os.environ.get(variable)
        if scope == [resume_case]:
            if not fixture or not Path(fixture).is_dir():
                raise SystemExit(f"{variable} must name an existing fixture directory for resume")
            resume = Path(fixture), directory
        elif tuple(scope) in producer_scopes and fixture:
            destination = Path(fixture)
            if destination.exists() or destination.is_symlink() or not destination.parent.is_dir():
                raise SystemExit(f"{variable} must name a new path in an existing directory")
            child_env[capture_flag] = "1"
            capture.append((directory, destination))
    with tempfile.TemporaryDirectory(prefix="hacker élite session startup ") as temp:
        root = Path(temp)
        fixtures(root, Path(base))
        shutil.copyfile(Path(__file__).with_name("fixtures") / "authored-lan-opening.txt", root / "authored-lan.txt")
        model = json.loads((Path(base) / "manifest.json").read_text())
        if tuple(scope) in ((), ("--opening-campaign-rule",)):
            campaign_opening_fixtures(root, model)
            legacy_campaign_value_fixtures(root, model)
        pack = root / "boot-fixtures/authored-custom"
        manifest = gameplay_pack(pack)
        manifest["id"] = "org.example.authored-lan"
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        manifest["requires"] += ["authored-lan-opening-v1", "company-world-v1", "company-stock-v1",
                                  "company-mainframe-creation-v1", "company-lan-creation-v1",
                                  "company-access-terminal-v1", "computer-revelation-v1", "plot-companies-v1", "plot-opening-v1"]
        declaration = copy.deepcopy(model["behaviors"]["world.authored-lan"])
        declaration["script"] = "scripts/import.lua"
        plot = copy.deepcopy(model["behaviors"]["world.plot-companies"])
        plot["script"] = declaration["script"]
        plot_opening = copy.deepcopy(model["behaviors"]["world.plot-opening"])
        plot_opening["script"] = "scripts/plot.lua"
        manifest["behaviors"] = {"import": declaration, "plot": plot, "plot-opening": plot_opening}
        manifest["replacements"] = {"hacker-elite:world.authored-lan": "import",
                                    "hacker-elite:world.plot-companies": "plot",
                                    "hacker-elite:world.plot-opening": "plot-opening"}
        write_json(pack / "manifest.json", manifest)
        source = behavior_script(Path(base), "world.authored-lan").read_text()
        native = 'host.computer(address, name, company, identity, identity, x, y, true, 1, false, 0x40, 5, 9, 0, true, true)'
        assert source.count(native) == 1
        arc = 'plot_company("ARC", 2, 50, -100, 8, 600)'
        assert source.count(arc) == 1
        (pack / declaration["script"]).write_text(
            source.replace(native, native.replace("0x40, 5", "0x40, 6")).replace(arc, arc.replace("-100", "-99"))
        )
        (pack / plot_opening["script"]).write_text('''return {initialize=function()
    host.revelation_version(0.5)
    host.schedule_scene_two(host.date(2010, 3, 26, 7))
    return nil
end}
''')
        if resume:
            source, directory = resume
            shutil.copytree(source, root / directory)
        result = subprocess.run(
            [
                contract,
                str(root),
                data,
                base,
                str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf"),
                *scope,
            ],
            cwd=root,
            env=child_env,
            capture_output=True,
            encoding="utf-8",
            timeout=timeouts[tuple(scope)],
            check=False,
        )
        assert "startup-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
        if tuple(scope) in (("--arc-ending-tie",), ("--campaign",)):
            candidates = re.findall(r"Campaign ending candidate act=(\d+) scene=(\d+) date=(\d+)",
                                    result.stderr)
            assert [row[:2] for row in candidates] == [("5", "6"), ("5", "7")], candidates
            assert candidates[0][2] == candidates[1][2], candidates
        for directory, destination in capture:
            shutil.copytree(root / directory, destination)
