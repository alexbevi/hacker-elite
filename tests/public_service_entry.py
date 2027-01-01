# SPDX-License-Identifier: GPL-3.0-or-later
"""Native public bank/InterNIC entry, role routing and checked C++ publication."""
import copy
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import zipfile

from catalog_fixture import message, write_json
from catalog_selection_fixture import translation_fixture
from desktop import fixtures
from gameplay_pack_fixture import behavior_script, gameplay_pack
from tiff_probe import tiff
from view_fixture import lan_preview_fixture, reload_fixture, view_imports, view_pack


def entry_assets(root):
    with zipfile.ZipFile(root / 'graphics.dat') as archive:
        theme = archive.read('graphics/theme.txt').decode()
    (root / 'graphics/theme.txt').write_text(theme + '\nMenuText 1 1 1\n')
    (root / 'graphics/software/go.tif').write_bytes(tiff(20, 15, 3, bytes([80, 160, 30]) * 20 * 15))
    (root / 'graphics/software/lan.tif').write_bytes(tiff(20, 15, 3, bytes([30, 140, 180]) * 20 * 15))
    (root / 'graphics/passwordscreen.tif').write_bytes(tiff(220, 110, 3, bytes([40, 20, 60]) * 220 * 110))
    for name, color in (("accessdenied", [140, 0, 0]), ("accessgranted", [0, 140, 0])):
        (root / f"graphics/{name}.tif").write_bytes(tiff(100, 20, 3, bytes(color) * 2000))
    for suffix in ("", "_h", "_c"):
        (root / f"graphics/proceed{suffix}.tif").write_bytes(tiff(80, 15, 3, bytes([50, 120, 130]) * 1200))
    (root / 'sounds/login.wav').write_bytes((root / 'sounds/close.wav').read_bytes())


def prepare(root, base):
    fixtures(root, base)
    entry_assets(root)
    model = json.loads((base / 'manifest.json').read_text())
    folder = root / 'plot-personal'
    manifest = gameplay_pack(folder)
    manifest['dependencies'] = {'hacker-elite': model['version']}
    manifest['requires'] += ['plot-scene-v25', 'plot-scene-v41', 'plot-reply-v2', 'campaign-agent-home-effects-v1',
                             'plot-scene-try-agent-file-v1']
    scene = copy.deepcopy(model['behaviors']['world.plot-scene'])
    scene['script'] = 'scripts/flow.lua'
    manifest['behaviors'] = {'scene': scene}
    manifest['replacements'] = {'hacker-elite:world.plot-scene': 'scene'}
    reply = copy.deepcopy(model['behaviors']['world.plot-reply'])
    reply['script'] = 'scripts/reply.lua'
    manifest['behaviors']['reply'] = reply
    manifest['replacements']['hacker-elite:world.plot-reply'] = 'reply'
    write_json(folder / 'manifest.json', manifest)
    catalog = folder / 'locales/en.json'
    messages = json.loads(catalog.read_text())
    messages['messages'].update({'scene-sender': 'The Observers', 'scene-subject': 'Field station access',
                                 'scene-body': 'The next weather report is ready at the field station.',
                                 'reply-subject': 'Forecast archived', 'reply-body': 'The observatory filed your report.',
                                 'log-calibration': 'Calibrated rain gauge.',
                                 'log-antenna': 'Checked antenna ballast.',
                                 'weather-subject': 'Weather dispatch', 'weather-body': 'The noon readings are ready.',
                                 'maintenance-subject': 'Maintenance note',
                                 'closed-title': 'Field station', 'closed-subtitle': 'Archive closed',
                                 'closed-body': 'The field station has closed for the season.',
                                 'maintenance-body': 'The relay tested clear.\n' * 20 + 'Replace the spare antenna.\n' * 20})
    write_json(catalog, messages)
    (folder / 'scripts/flow.lua').write_text('''return {run=function(date, act, scene)
        assert(act == 2 and host.agent_count() == 2)
        host.set_campaign_phase(act, scene)
        if scene == 4 or scene == 5 then
            local manager = host.remembered_agent("station-manager")
            assert(host.random(1, 20) >= 1)
            host.connect_agent(manager, "10.20.30.41")
            assert(not host.try_deposit_agent_file(manager, "Oversized archive", 20, 2, 1.25, 1))
            assert(host.try_deposit_agent_file(manager, "Wind archive", 4, 2, 1.25, 6))
            local address = "10.20.30.54"
            for _, recipient in ipairs({0, 2}) do
                local message = host.notice(recipient, "observatory@fixture", "org.example.flow:scene-sender",
                    "org.example.flow:scene-subject", "org.example.flow:scene-body")
                host.notice_link(message, address)
                host.notice_code(message, address, "", "personal-fixture-code")
            end
            assert(scene == 4)
            return nil
        end
        if scene == 6 or scene == 7 or scene == 8 then
            local address = "10.20.30.54"
            local sender_key = "org.example.flow:scene-sender"
            local outgoing = host.send_personal_mail(address, 10, 0, "dispatch@fixture.test", sender_key)
            assert(host.send_personal_mail(address, 20, 0, "archive@fixture.test", sender_key) == 0)
            if scene == 8 then
                assert(outgoing == 0 and host.personal_mail_state(address, 10) == "sent")
                return nil
            end
            assert(outgoing > 0 and host.personal_mail_state(address, 10) == "sent")
            assert(host.send_personal_mail(address, 10, 0, "dispatch@fixture.test", sender_key) == 0)
            host.notice_link(outgoing, "10.20.30.55")
            host.notice_code(outgoing, "10.20.30.55", "", "spare-fixture-code")
            host.schedule_scene(date + 7200, act, 8)
            assert(scene == 7)
            return nil
        end
        if scene == 10 then
            local address = "10.20.30.54"
            local sender_key = "org.example.flow:scene-sender"
            assert(host.send_personal_mail(address, 10, 0, "relay@fixture.test", sender_key) > 0)
            host.queue_repeatable_personal_mail(address, 10, "dispatch@fixture.test",
                "org.example.flow:weather-subject", "org.example.flow:weather-body")
            assert(host.personal_mail_state(address, 10) == "pending")
            return nil
        end
        if scene == 11 then
            host.queue_personal_mail("10.20.30.54", 30, "weather@fixture.test",
                "org.example.flow:weather-subject", "org.example.flow:weather-body")
            return nil
        end
        if scene == 3 then
            assert(host.personal_mail_state("10.20.30.54", 10) == "sent")
            assert(host.personal_mail_state("10.20.30.54", 20) == "cancelled")
            assert(host.personal_mail_state("10.20.30.55", 20) == "absent")
            assert(host.personal_mail_cancelled(20, "archive@fixture.test"))
            assert(not host.personal_mail_cancelled(20, "dispatch@fixture.test"))
            assert(not host.personal_mail_cancelled(10, "dispatch@fixture.test"))
            host.append_scene_log("10.20.30.54", "unknown", " ", "org.example.flow:log-antenna")
            return nil
        end
        if scene == 2 then
            local manager = host.remembered_agent("station-manager")
            assert(host.agent_name(manager) == "Fixture Company")
            host.protect_agent_home(manager, "rotated-personal-key", 55, 5)
            return nil
        end
        if scene == 9 then
            local manager = host.remembered_agent("station-manager")
            local discard_mail, clear_infection = 16, 32
            local effects = discard_mail | clear_infection
            local title = "org.example.flow:closed-title"
            local subtitle = "org.example.flow:closed-subtitle"
            local body = "org.example.flow:closed-body"
            assert(host.close_agent_home_effects(manager, effects, title, subtitle, body))
            assert(not host.agent_home_available(manager))
            assert(not host.close_agent_home_effects(manager, effects, "org.example.flow:weather-subject", subtitle, body))
            assert(host.close_agent_home_effects(manager, effects, title, subtitle, body))
            return nil
        end
        assert(host.agent_name(1) == "Fixture Company" and host.agent_name(2) == "Zeta Observer")
        assert(host.agent_status(1) == 0 and host.agent_status(2) == 17)
        assert(host.agent_uplink_score(1) == 22 and host.agent_uplink_score(2) == 12)
        assert(host.remembered_agent("station-manager") == 0)
        host.remember_agent("station-manager", 1)
        host.remember_agent("relief-observer", 2)
        local address = host.protect_agent_home(1, "personal-fixture-code", 50, 5)
        assert(address == "10.20.30.54")
        assert(host.protect_agent_home(2, "spare-fixture-code", 25, 8) == "10.20.30.55")
        assert(host.location_count() >= 2 and host.location_address(1) == "127.0.0.1")
        host.queue_personal_mail(address, 10, "dispatch@fixture.test",
            "org.example.flow:weather-subject", "org.example.flow:weather-body")
        host.queue_personal_mail(address, 20, "archive@fixture.test",
            "org.example.flow:maintenance-subject", "org.example.flow:maintenance-body")
        host.queue_repeatable_personal_mail(address, 20, "archive@fixture.test",
            "org.example.flow:maintenance-subject", "org.example.flow:maintenance-body")
        assert(host.personal_mail_state(address, 20) == "pending")
        host.append_scene_log(address, "unknown", "unknown", "org.example.flow:log-calibration")
        host.append_scene_log(address, host.location_address(1), " ", "org.example.flow:log-antenna")
        assert(scene == 1)
        return nil
    end}''')
    (folder / 'scripts/reply.lua').write_text('''return {handle=function(date, recipient, body)
        if recipient ~= "observatory@fixture" then return false end
        assert(body == "Weather report filed.")
        local manager = host.remembered_agent("station-manager")
        local observer = host.remembered_agent("relief-observer")
        assert(host.agent_name(manager) == "Fixture Company" and host.agent_name(observer) == "Zeta Observer")
        if host.agent_uplink_score(observer) == 99 then
            assert(manager == 2 and observer == 1 and host.agent_uplink_score(manager) == 1)
        else
            assert(manager == 1 and observer == 2 and host.agent_uplink_score(manager) == 22)
        end
        host.remember_agent("report-recipient", manager)
        host.notice(0, recipient, "org.example.flow:scene-sender", "org.example.flow:reply-subject",
            "org.example.flow:reply-body")
        return true
    end}''')
    for name, key in [('password-entry-failure', 'remote.password.subtitle'),
                      ('password-menu-failure', 'public-service.internic.admin.logs.label'),
                      ('password-logs-failure', 'remote.logs.header.action'),
                      ('password-panel', 'remote.password.panel.heading')]:
        catalog, _ = translation_fixture(root / name, identity='org.example.password-text',
            namespace='hacker-elite', locale='en', messages={key: message('Selected panel é' if name == 'password-panel' else 'invalid\ncaption')}, replaces=[key])
        catalog['dependencies']['hacker-elite'] = model['version']
        write_json(root / name / 'manifest.json', catalog)
    for name, text in [('catalog', 'Centre e\u0301 public'), ('bad-body', '\U0010ffff')]:
        catalog, _ = translation_fixture(root / name, identity='org.example.service-text',
            namespace='hacker-elite', locale='en', messages={'public-service.internic.welcome.body': message(text)},
            replaces=['public-service.internic.welcome.body'])
        catalog['dependencies']['hacker-elite'] = model['version']
        write_json(root / name / 'manifest.json', catalog)
    folder = root / 'named-bank'
    manifest = gameplay_pack(folder)
    manifest['dependencies'] = {'hacker-elite': model['version']}
    manifest['requires'].append('initialized-computers-v3')
    manifest['requires'].append('computer-revelation-v1')
    declaration = copy.deepcopy(model['behaviors']['world.initialized-computers'])
    declaration['script'] = 'scripts/flow.lua'
    manifest['behaviors'] = {'rule': declaration}
    manifest['replacements'] = {'hacker-elite:world.initialized-computers': 'rule'}
    write_json(folder / 'manifest.json', manifest)
    (folder / 'scripts/flow.lua').write_text(behavior_script(base, 'world.initialized-computers').read_text().replace('"Uplink"', '"Lua Uplink"'))
    folder = root / 'private-bank'
    manifest = gameplay_pack(folder)
    manifest['dependencies'] = {'hacker-elite': model['version']}
    manifest['requires'].append('world-authentication-v10')
    declaration = copy.deepcopy(model['behaviors']['world.authentication'])
    declaration['script'] = 'scripts/flow.lua'
    manifest['behaviors'] = {'rule': declaration}
    manifest['replacements'] = {'hacker-elite:world.authentication': 'rule'}
    write_json(folder / 'manifest.json', manifest)
    source = behavior_script(base, 'world.authentication').read_text()
    marker = 'if not running then return "offline" end'
    assert source.count(marker) == 1
    (folder / 'scripts/flow.lua').write_text(source.replace(marker,
        'if host.computer_role()=="player-bank" then return "private" end\n        ' + marker))
    folder = root / 'changed-initializer'
    manifest = gameplay_pack(folder)
    manifest['dependencies'] = {'hacker-elite': model['version']}
    manifest['requires'].append('initialized-computers-v3')
    declaration = copy.deepcopy(model['behaviors']['world.initialized-computers'])
    declaration['script'] = 'scripts/flow.lua'
    manifest['behaviors'] = {'rule': declaration}
    manifest['replacements'] = {'hacker-elite:world.initialized-computers': 'rule'}
    write_json(folder / 'manifest.json', manifest)
    (folder / 'scripts/flow.lua').write_text('error("Known-empty preparation must skip this provider")')


def lan_router_entry(command, root):
    def run(mode):
        result = subprocess.run([*command, mode], cwd=root, capture_output=True, text=True, timeout=90)
        print(result.stdout, end='', flush=True)
        assert result.returncode == 0, result.stderr

    run('lan')
    saved = {}
    for name, layout, has_topology in [('lan-router', 'lan-router', False), ('lan-untyped', None, False),
                                       ('lan-hubs', 'lan-router', True), ('lan-anchors', 'lan-router', True),
                                       ('lan-no-upgrade', 'lan-router', True)]:
        profiles = root / (name + '-profiles')
        records = [json.loads(p.read_bytes()[8:-4]) for p in profiles.iterdir() if p.suffix in ('.state0', '.state1')]
        wire = max(records, key=lambda record: record['state']['generation'])
        router = next(c for c in wire['state']['company_world']['computers'] if c['address'] == '10.20.30.48')
        assert router.get('layout') == layout
        assert bool(router.get('lan_topology')) == has_topology
        if has_topology:
            nodes = {node['id']: node for node in router['lan_topology']['nodes']}
            expected_ids = [3, 7, 17, 20, 31, 49]
            if name == 'lan-anchors':
                expected_ids.extend([50, 51])
            assert list(nodes) == expected_ids
            if name == 'lan-hubs':
                assert nodes[3]['authored_note'] == "East wing · étage 2"
            assert nodes[3]['visibility'] == 2
            anchors = [edge.get('anchors') for edge in router['lan_topology']['links']]
            if name == 'lan-anchors':
                assert wire['version'] >= 85
                assert anchors == [{'from': [1.0, 0.0], 'to': [0.0, 0.0]},
                                   {'from': [0.25, 1.0], 'to': [1.0, 0.0]}, None,
                                   {'from': [1.0, 1.0], 'to': [1.0, 0.0]}, None,
                                   {'from': [1.0, 1.0], 'to': [1.0, 0.0]},
                                   {'from': [1.0, 1.0], 'to': [0.5, 0.0]}]
                assert nodes[49]['visibility'] == 0 and nodes[50]['visibility'] == 2
                assert nodes[51]['visibility'] == 0
            else:
                assert all(value is None for value in anchors)
        saved.update({p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.iterdir() if p.is_file()})
    run('lan-restore')
    assert {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in saved} == saved, 'Router restore wrote storage'


def copy_captures(root):
    if '--capture' not in sys.argv:
        return
    target = Path(sys.argv[sys.argv.index('--capture') + 1]).resolve()
    target.mkdir(parents=True, exist_ok=True)
    for pattern in ('*-entry*.bmp', 'internic-*.bmp'):
        for source in root.glob(pattern):
            shutil.copy2(source, target / source.name)


def lan_tool_entry(command, root, base, tool):
    model = json.loads((base / 'manifest.json').read_text())
    behavior = 'tasks.lan-' + tool
    target = 'hacker-elite:' + behavior
    if tool == 'scan':
        required, args = 'function() return 60 end', 'required, completed, units, version'
        variants = {'custom': 'if host.node_value(4, "visibility") < 2 then host.reveal(4, 2) end',
                    'error': 'host.reveal(1, 2); error("fixture scan refused")'}
    else:
        required, args = 'function(stage) return stage == "system" and 20 or 30 end', 'stage, required, completed, units, version, target, current'
        variants = {'custom': '''if stage == "links" and host.link_value(1, "visibility") < 3 then
                          host.reveal_link(1, 3); host.reveal(2, 1) end''',
                    'error': '''if stage == "links" then
                          host.reveal_link(0, 3); host.reveal(1, 1); error("fixture probe refused") end''',
                    'blocked': '''if stage == "links" then host.reveal_link(4, 3) end'''}
    for variant, reveal in variants.items():
        name = f'lan-{tool}-{variant}'
        folder = root / name
        manifest = gameplay_pack(folder)
        declaration = copy.deepcopy(model['behaviors'][behavior])
        declaration['script'] = 'scripts/flow.lua'
        manifest['dependencies'] = {'hacker-elite': model['version']}
        manifest['requires'].append(f'lan-{tool}-v1')
        manifest['behaviors'] = {'rule': declaration}
        manifest['replacements'] = {target: 'rule'}
        if tool == 'scan' and variant == 'custom':
            manifest['requires'].append('views-v1')
            manifest['views'] = {
                'progress': {'script': 'scripts/progress.lua'},
                'program': {'script': 'scripts/program.lua', 'replaces': 'hacker-elite:progress-panel-program'},
            }
            manifest['view_modules'] = {}
            for name, path in view_imports(base, model, 'progress-tool-window').items():
                script = f'scripts/{name}.lua'
                manifest['view_modules'][name] = {'script': script}
                module = path.read_text(encoding='utf-8')
                (folder / script).write_text(module.replace('LAN_Scan', 'Field_Scan'), encoding='utf-8')
            modules = manifest['view_modules']
            modules['base_progress_panel'] = modules['progress_panel']
            modules['progress_panel'] = {'script': 'scripts/shifted_panel.lua', 'imports': ['base_progress_panel']}
            (folder / 'scripts/shifted_panel.lua').write_text('''
local panel = (...).base_progress_panel

local function controls(prefix, instance)
  local control = panel.controls(prefix, instance)
  return function(role, x, y, ...)
    control(role, x + 24, y, ...)
  end
end

return {controls = controls, art = panel.art}
''', encoding='utf-8')
            replacements = {
                'window': 'progress-tool-window',
                'input': 'progress-panel-input',
                'captions': 'progress-panel-caption-requirements',
            }
            for name, target_view in replacements.items():
                declaration = dict(model['views'][target_view])
                source = (base / declaration['script']).read_text(encoding='utf-8')
                declaration.update(script=f'scripts/{name}.lua', replaces=f'hacker-elite:{target_view}')
                manifest['views'][name] = declaration
                (folder / declaration['script']).write_text(source, encoding='utf-8')
            manifest['views']['route'] = {
                'script': 'scripts/route.lua', 'replaces': 'hacker-elite:progress-panel-policy-route',
            }
            (folder / 'scripts/route.lua').write_text('''local function empty() return "" end
local function handle(program)
  assert(program == "Field_Scan")
  return "org.example.flow:progress"
end
return {open = empty, compose = empty, handle = handle}
''', encoding='utf-8')
            (folder / 'scripts/program.lua').write_text(
                'return {select = function(kind) assert(kind == "lan-scan"); return "Field_Scan" end}',
                encoding='utf-8')
            (folder / 'scripts/progress.lua').write_text('''return { handle = function(program, before, after, displayed, required, completed)
  assert(program == "Field_Scan")
  local width = required > 0 and completed * 120 // required or 0
  host.set_width(after == "finished" and 77 or width)
  return before == after and "" or after
end }
''', encoding='utf-8')
        write_json(folder / 'manifest.json', manifest)
        (folder / 'scripts/flow.lua').write_text(f'''return {{
            required = {required},
            advance = function({args})
                {reveal}
                return math.min(required, completed + units)
            end
        }}''')

    if tool == 'scan':
        admission_source = '''return { choose = function(tool, phase, go, connected)
  assert(tool == "scan")
  if go then return "start-scan" end
  if phase ~= "scanning" then return "hold" end
  return connected and "advance" or "retire"
end }
'''
        for mode, source in (
            ('admission', admission_source),
            ('admission-error', admission_source.replace('return connected and "advance" or "retire"',
                                                        'return "start-target"')),
        ):
            folder = root / f'lan-scan-{mode}'
            manifest = gameplay_pack(folder)
            name = 'tasks.lan-discovery-admission'
            manifest['dependencies'] = {'hacker-elite': model['version']}
            manifest['requires'].append('lan-discovery-admission-v1')
            manifest['behaviors'] = {'admission': dict(model['behaviors'][name], script='scripts/admission.lua')}
            manifest['replacements'] = {'hacker-elite:' + name: 'admission'}
            (folder / 'scripts/admission.lua').write_text(source, encoding='utf-8')
            write_json(folder / 'manifest.json', manifest)
        folder = root / 'lan-scan-phase'
        manifest = gameplay_pack(folder)
        name = 'tasks.lan-scan-flow'
        manifest['dependencies'] = {'hacker-elite': model['version']}
        manifest['requires'].append('lan-scan-flow-v1')
        manifest['behaviors'] = {'phase': dict(model['behaviors'][name], script='scripts/phase.lua')}
        manifest['replacements'] = {'hacker-elite:' + name: 'phase'}
        (folder / 'scripts/phase.lua').write_text('''return { choose = function(starting, endpoint)
  if starting then return endpoint == "non-lan" and "start" or "unavailable" end
  assert(endpoint == "non-lan")
  return "finish-empty"
end }
''', encoding='utf-8')
        write_json(folder / 'manifest.json', manifest)
        for case, work, phase in (
            ('provider', 'org.example.flow:work', 'org.example.flow:phase'),
            ('foreign-provider', 'org.example.unrelated:work', 'tasks.lan-scan-flow'),
            ('wrong-provider', 'tasks.lan-probe', 'tasks.lan-scan-flow'),
        ):
            folder = root / f'lan-scan-{case}'
            manifest = gameplay_pack(folder)
            name = 'tasks.lan-tool-selector'
            manifest['dependencies'] = {'hacker-elite': model['version']}
            manifest['requires'].append('lan-tool-selection-v1')
            manifest['behaviors'] = {'selector': dict(model['behaviors'][name], script='scripts/select.lua')}
            manifest['replacements'] = {'hacker-elite:' + name: 'selector'}
            (folder / 'scripts/select.lua').write_text(f'''return {{ select = function(tool, version)
  assert(tool == "scan" and version == 3)
  host.bind("{work}", "{phase}", "tasks.lan-discovery-admission")
  return nil
end }}
''', encoding='utf-8')
            if case == 'provider':
                manifest['requires'].extend(['lan-scan-v1', 'lan-scan-flow-v1'])
                manifest['behaviors']['work'] = dict(model['behaviors']['tasks.lan-scan'], script='scripts/work.lua')
                manifest['behaviors']['phase'] = dict(model['behaviors']['tasks.lan-scan-flow'], script='scripts/phase.lua')
                (folder / 'scripts/work.lua').write_text('''return {
  required = function() return 60 end,
  advance = function(required, completed, units)
    if host.node_value(4, "visibility") < 2 then host.reveal(4, 2) end
    return math.min(required, completed + units)
  end,
}
''', encoding='utf-8')
                (folder / 'scripts/phase.lua').write_text('''return { choose = function(starting, endpoint, ready, _, _, completed)
  assert(endpoint == "lan" and ready)
  if starting then return "start" end
  return completed >= 20 and "finish" or "discover"
end }
''', encoding='utf-8')
            write_json(folder / 'manifest.json', manifest)
        invalid = view_pack(root, model['version'], 'lan-scan-progress-error', 'lan-tool-progress')
        (invalid / 'layout.lua').write_text('''
return { handle = function(_, before, after, _, _, _, _, discovered)
  host.set_width(0)
  if discovered then host.move_in(300) end
  return before == after and "" or after
end }
''', encoding='utf-8')

    if tool == 'probe':
        for mode in ('flow', 'flow-error'):
            folder = root / f'lan-probe-{mode}'
            manifest = gameplay_pack(folder)
            name = 'tasks.lan-probe-flow'
            manifest['dependencies'] = {'hacker-elite': model['version']}
            manifest['requires'].append('lan-probe-flow-v1')
            manifest['behaviors'] = {'flow': dict(model['behaviors'][name], script='scripts/flow.lua')}
            manifest['replacements'] = {'hacker-elite:' + name: 'flow'}
            reject = 'true' if mode == 'flow-error' else 'false'
            (folder / 'scripts/flow.lua').write_text(f'''return {{ choose = function(moment, stage, identified, ready, required, completed)
  if moment == "before" then return "discover" end
  if stage == "system" then
    if identified and completed >= 20 then return "links" end
    return "continue"
  end
  if {reject} then return "links" end
  return completed == required and "finish" or "continue"
end }}
''', encoding='utf-8')
            write_json(folder / 'manifest.json', manifest)

        folder = root / 'lan-probe-target-admission'
        manifest = gameplay_pack(folder)
        name = 'tasks.lan-target-admission'
        manifest['dependencies'] = {'hacker-elite': model['version']}
        manifest['requires'].append('lan-target-admission-v1')
        manifest['behaviors'] = {'admission': dict(model['behaviors'][name], script='scripts/admission.lua')}
        manifest['replacements'] = {'hacker-elite:' + name: 'admission'}
        (folder / 'scripts/admission.lua').write_text('''return { choose = function(tool, phase, kind, node)
  assert(tool == "probe")
  if phase == "targeted" and kind == "hub" and node == 20 then return "ignore" end
  return "place"
end }
''', encoding='utf-8')
        write_json(folder / 'manifest.json', manifest)

    def run(mode):
        result = subprocess.run([*command, mode], cwd=root, capture_output=True, text=True, timeout=90)
        print(result.stdout, end='', flush=True)
        assert result.returncode == 0, result.stderr

    run(tool)
    saved = {}
    scenarios = ('default', 'custom', 'partial', 'admission') if tool == 'scan' else ('default', 'custom', 'partial')
    for scenario in scenarios:
        name = f'lan-{tool}-{scenario}'
        profiles = root / (name + '-profiles')
        wire = max((json.loads(p.read_bytes()[8:-4]) for p in profiles.glob('Agent.state[01]')),
                   key=lambda record: record['state']['generation'])
        router = next(c for c in wire['state']['company_world']['computers'] if c['address'] == '10.20.30.48')
        if tool == 'scan':
            assert router['lan_topology']['nodes'][3]['scan'] == {'threshold': 1023, 'difficulty': 1}
        else:
            assert router['lan_topology']['links'][2]['probe'] == {'threshold': 1023, 'difficulty': 1}
            assert router['lan_topology']['nodes'][0]['scan'] == {'threshold': 42, 'difficulty': 0}
        saved.update({p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.iterdir() if p.is_file()})
    run(tool + '-restore')
    assert {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in saved} == saved, 'LAN tool restore wrote storage'


def fixed_notice_entry(command, root, base):
    folder = root / 'fixed-notices-custom'
    model = json.loads((base / 'manifest.json').read_text())
    manifest = gameplay_pack(folder)
    manifest['dependencies'] = {'hacker-elite': model['version']}
    recovery = copy.deepcopy(model['behaviors']['world.fixed-notices'])
    recovery['script'] = 'scripts/recovery.lua'
    manifest['behaviors'] = {'notices': recovery}
    manifest['replacements'] = {'hacker-elite:world.fixed-notices': 'notices'}
    write_json(folder / 'manifest.json', manifest)
    (folder / 'scripts/recovery.lua').write_text('''
return { recover_notice = function(role)
    if role == "ocp-notice" and host.existing_site("10.20.30.52", "Alternate Monitor", "OCP") then
        return "10.20.30.52"
    end
    return ""
end }
''')

    def run(mode):
        result = subprocess.run([*command, mode], cwd=root, capture_output=True, text=True, timeout=90)
        assert result.returncode == 0, result.stderr

    for mode in ('fixed-notices', 'fixed-notices-custom'):
        run(mode)
        saved = {p: (p.read_bytes(), p.stat().st_mtime_ns)
                 for p in (root / (mode + '-profiles')).iterdir() if p.is_file()}
        run(mode + '-restore')
        assert {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in saved} == saved, 'Notice recovery wrote storage'


def notebook_fixture(root, base):
    pack = shutil.copytree(base, root / "studio")
    model = json.loads((pack / "manifest.json").read_text())
    write_json(pack / "original.json", model)
    topics = model["view_modules"]["service_topics"]
    source = (pack / topics["script"]).read_text()
    marker = 'introversion = {'
    assert source.count(marker) == 1
    topics["script"] = "src/app/extended.lua"
    (pack / topics["script"]).write_text(source.replace(marker, marker + '"draft", '))
    catalog = json.loads((pack / model["catalogs"]["en"]).read_text())
    catalog["messages"].update({
        "public-service.introversion.topic.draft.title": "Working draft",
        "public-service.introversion.topic.draft.body": "This note was added while the notebook was open.",
    })
    model["catalogs"]["en"] = "locales/extended.json"
    write_json(pack / model["catalogs"]["en"], catalog)
    write_json(pack / "extended.json", model)
    return pack


def topical_service_entry(command, root, base, site, operation, secret):
    if site == "introversion":
        command = [*command[:3], str(notebook_fixture(root, base)), *command[4:]]
    folder = root / (site + '-restricted')
    model = json.loads((base / 'manifest.json').read_text())
    manifest = gameplay_pack(folder)
    manifest['dependencies'] = {'hacker-elite': model['version']}
    manifest['requires'].append('world-authentication-v10')
    authentication = copy.deepcopy(model['behaviors']['world.authentication'])
    authentication['script'] = 'scripts/access.lua'
    manifest['behaviors'] = {'access': authentication}
    manifest['replacements'] = {'hacker-elite:world.authentication': 'access'}
    write_json(folder / 'manifest.json', manifest)
    source = behavior_script(base, 'world.authentication').read_text()
    marker = '        local threshold\n'
    assert source.count(marker) == 1
    (folder / 'scripts/access.lua').write_text(source.replace(marker,
        f'        if operation == "{operation}" then return false end\n' + marker))

    def run(mode):
        result = subprocess.run([*command, mode], cwd=root, capture_output=True, text=True, timeout=90)
        assert secret not in result.stdout + result.stderr
        assert result.returncode == 0, result.stderr

    for mode in (site, site + '-restricted'):
        run(mode)
        saved = {p: (p.read_bytes(), p.stat().st_mtime_ns)
                 for p in (root / (mode + '-profiles')).iterdir() if p.is_file()}
        run(mode + '-restore')
        assert {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in saved} == saved, f'{site} recovery wrote storage'

    if site == 'protovision':
        failure = '''
return {finish=function(completed)
    host.complete("hacker-elite:news.protovision.headline", "hacker-elite:news.protovision.details")
    error("synthetic failure after staging the article")
end}
'''
        decline = 'return {finish=function(completed) return nil end}'
        for mode, script in (('protovision-failed', failure), ('protovision-declined', decline)):
            folder = root / mode
            manifest = gameplay_pack(folder)
            manifest['dependencies'] = {'hacker-elite': model['version']}
            finish = copy.deepcopy(model['behaviors']['world.protovision-completion'])
            finish['script'] = 'scripts/finish.lua'
            manifest['behaviors'] = {'finish': finish}
            manifest['replacements'] = {'hacker-elite:world.protovision-completion': 'finish'}
            if mode == 'protovision-declined':
                manifest['requires'].append('views-v1')
                manifest['views'] = {'input': {'script': 'late-input.lua', 'replaces': 'hacker-elite:desktop-early-input'}}
                (folder / 'late-input.lua').write_text(
                    'return {order = function() return "file-tool ip-lookup remote-page composer-edit public-form '
                    'computer-menu public-service password composer-enter remote-simulation" end}',
                    encoding='utf-8')
            write_json(folder / 'manifest.json', manifest)
            (folder / 'scripts/finish.lua').write_text(script)
            run(mode)
            profiles = root / (mode + '-profiles')
            saved = {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.iterdir() if p.is_file()}
            run(mode + '-restore')
            assert {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in saved} == saved, f'{mode} wrote storage'

        checkpoint = root / 'protovision-checkpoint-profiles'
        shutil.copytree(root / 'protovision-profiles', checkpoint)
        run('protovision-checkpoint')
        wire = max((json.loads(p.read_bytes()[8:-4]) for p in checkpoint.glob('Agent.state[01]')),
                   key=lambda value: value['state']['generation'])
        assert wire['version'] == 148
        assert wire['state']['progress']['completed_objectives'] == [5, 11]
        assert len(wire['state']['news']) == 2
        saved = {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in checkpoint.iterdir() if p.is_file()}
        run('protovision-checkpoint-restore')
        assert {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in saved} == saved, 'Repeat exercise close wrote storage'


def alternate_topic_forms(root, base):
    model = json.loads((base / "manifest.json").read_text())
    folder = view_pack(root, model["version"], "alternate-topic-forms", "public-topic-form")
    manifest = json.loads((folder / "manifest.json").read_text())
    entry = dict(model["entry"], replaces="hacker-elite:entry")
    reader = model["views"]["service-topic"]
    exercise = model["views"]["signal-exercise"]
    router = model["views"]["public-topic-form"]
    imports = set(entry["imports"] + reader["imports"] + router["imports"] + exercise.get("imports", []))
    manifest["view_modules"] = {name: model["view_modules"][name] for name in imports}
    for module in manifest["view_modules"].values():
        destination = folder / module["script"]
        destination.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(base / module["script"], destination)
    manifest["views"] |= {"entry": entry, "featured": reader, "exercise": exercise}
    manifest["views"]["input"] = {"script": "input.lua", "replaces": "hacker-elite:desktop-early-input"}
    (folder / "input.lua").write_text(
        'return {order = function() return "software-launcher captured-pointer secondary-release remote-simulation development-shortcut revelation-tracker notification-pane memory-pane file-tool ip-lookup remote-page '
        'composer-edit public-form computer-menu public-service password composer-enter" end}',
        encoding="utf-8")
    manifest["views"]["window"]["imports"] = router["imports"]
    (folder / "layout.lua").write_text("""
local topics = (...).service_topics

local function handle(site, phase, topic)
    if site == "andromeda" and phase == "topic" and topic == "charter" then
        return "fixture.featured"
    end
    if site == "protovision" and phase == "exercise" then
        return "fixture.exercise"
    end
    return topics.operation(site, phase, topic)
end

local function empty() return "" end

return { open = empty, compose = empty, handle = handle }
""")

    entry_path = folder / entry["script"]
    entry_source = (base / entry["script"]).read_text()
    marker = '    ["andromeda.public-welcome"] = public_welcome,'
    assert entry_source.count(marker) == 1
    entry_path.write_text(entry_source.replace(
        marker, marker + '\n    ["fixture.featured"] = form("alternate-topic-forms:featured", "none", nil, acknowledge),'
                       + '\n    ["fixture.exercise"] = form("alternate-topic-forms:exercise", "none"),'
    ))
    reader_path = folder / reader["script"]
    reader_path.parent.mkdir(parents=True, exist_ok=True)
    reader_source = (base / reader["script"]).read_text()
    marker = 'subtitle = topic .. "title"'
    assert reader_source.count(marker) == 1
    reader_path.write_text(reader_source.replace(marker, 'subtitle = prefix .. "topic.directory.title"'))
    exercise_path = folder / exercise["script"]
    source = (base / exercise["script"]).read_text()
    marker = 'host.text(control .. "title",'
    assert source.count(marker) == 1
    exercise_path.write_text(source.replace(marker, 'host.text("alternate_exercise_title",'))
    write_json(folder / "manifest.json", manifest)


def action_failure_routes(root, base):
    version = json.loads((base / "manifest.json").read_text())["version"]
    for destination in ("desktop", "unavailable"):
        name = "action-failure-" + destination
        folder = view_pack(root, version, name, "desktop-action-failure", {
            "title": "Pack action notice",
            "body": "The current bulletin is still available.",
        })
        route = "desktop" if destination == "desktop" else "bank"
        (folder / "layout.lua").write_text(f"""
return {{handle = function(kind, bank, service)
    assert(kind == "public-service" and not bank and service)
    host.notice("{route}", "{name}:title", "{name}:body")
    return nil
end}}
""", encoding="utf-8")


def read_only_service_entry(command, root, site):
    def run(mode):
        result = subprocess.run([*command, mode], cwd=root, capture_output=True, text=True, timeout=90)
        assert 'public-service-private-key' not in result.stdout + result.stderr
        assert 'personal-fixture-code' not in result.stdout + result.stderr
        assert 'rotated-personal-key' not in result.stdout + result.stderr
        assert 'spare-fixture-code' not in result.stdout + result.stderr
        assert result.returncode == 0, result.stderr

    run(site)
    files = root / (site + '-profiles')
    saved = {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in files.iterdir() if p.is_file()}
    if site == 'plot-personal':
        body = max((json.loads(p.read_bytes()[8:-4]) for p in files.glob('Agent.state[01]')),
                   key=lambda record: record['state']['generation'])
        assert body['version'] >= 111 and body['state']['plot_phase'] == {'act': 2, 'scene': 7}
        assert any(computer.get('layout') == 'plot-personal'
                   for computer in body['state']['company_world']['computers'])
        assert [(row['id'], row['status']) for row in body['state']['personal_mail']] == [(10, 'sent'), (20, 'cancelled')]
        assert body['state']['plot_agents'] == [{'role': 'relief-observer', 'person': 1},
                                                {'role': 'station-manager', 'person': 2}]
    run(site + '-restore')
    assert {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in files.iterdir() if p.is_file()} == saved


def market_menus(command, root, version):
    for name, key in (("bad-market", "remote.stock-market.menu.subtitle"),
                      ("bad-admin", "remote.stock-market.admin.subtitle"),
                      ("bad-logs", "remote.logs.header.action")):
        manifest, _ = translation_fixture(root / name, namespace="hacker-elite", locale="en",
            messages={key: message("\U0010ffff")}, replaces=[key])
        manifest["dependencies"]["hacker-elite"] = version
        write_json(root / name / "manifest.json", manifest)
    pack = view_pack(root, version, "market-child-administration", "remote-menu-child")
    (pack / "layout.lua").write_text("""
local function handle(site, admin, operation, ...)
    assert(site == "stock-market" and not admin and operation == "stocks.browse")
    return "administration-menu"
end
return {handle = handle}
""", encoding="utf-8")
    for name, guest in (("market-child-hide-quotes", False), ("market-child-forge-administration", True)):
        pack = view_pack(root, version, name, "remote-menu-child-eligibility")
        (pack / "layout.lua").write_text(f"""
local function handle(site, admin, operation, ...)
    assert(site == "stock-market" and not admin and operation == "stocks.browse")
    local available = {{}}
    for _, child in ipairs({{...}}) do available[child] = true end
    assert(available["stocks.browse"])
    assert((available["administration-menu"] == nil) == {str(guest).lower()})
    return "administration-menu"
end
return {{handle = handle}}
""", encoding="utf-8")
    pack = view_pack(root, version, "market-return-administration", "remote-return-eligibility")
    (pack / "layout.lua").write_text("""
local function handle(page, site, parent, native_child, ...)
    assert(page == "quotes" and site == "stock-market" and parent == "" and native_child)
    for _, choice in ipairs({...}) do assert(choice ~= "administration") end
    return "administration"
end
return {handle = handle}
""", encoding="utf-8")
    menu_scenarios(command, root, "stock_market_menu.lua")


def public_menu_commands(source, replacements):
    marker = '      host.command("select", option.operation)'
    assert source.count(marker) == 1
    commands = ", ".join(f'[{json.dumps(key)}] = {json.dumps(value)}' for key, value in replacements.items())
    return source.replace(marker, f'      local commands = {{{commands}}}\n'
                                  '      host.command("select", commands[option.operation] or option.operation)')


def public_form_fixture(root, base, model):
    entry, menu = model["entry"], model["views"]["public-menu"]
    imports = entry["imports"] + menu["imports"]
    modules = {name: base / model["view_modules"][name]["script"] for name in imports}
    modules["base_entry"] = base / entry["script"]
    pack = view_pack(root, model["version"], "public-form-variant", "public-service-form", modules=modules)
    manifest = json.loads((pack / "manifest.json").read_text())
    manifest["view_modules"]["base_entry"]["imports"] = entry["imports"]
    manifest["views"]["window"].pop("imports")
    manifest["views"]["entry"] = {
        "script": "entry.lua", "replaces": "hacker-elite:entry", "imports": ["base_entry"],
    }
    manifest["views"]["menu"] = {"script": "menu-variant.lua", "imports": menu["imports"]}
    (pack / "layout.lua").write_text("""
local function handle(site, phase)
    assert(site == "internic")
    if phase == "menu" then return "internic.public-menu" end
    assert(phase == "administration")
    return "fixture.internic-admin"
end
return {handle = handle}
""", encoding="utf-8")
    wrapper = """
local base = (...).base_entry
local alias, canonical = "fixture.internic-admin", "internic.public-admin"
local function open(operation)
    if operation ~= alias then return base.open(operation) end
    host.adapter("ADAPTER")
    return "TARGET"
end
local function handle(operation, ...)
    return base.handle(operation == alias and canonical or operation, ...)
end
local function compose(operation, role)
    return base.compose(operation == alias and canonical or operation, role)
end
return {open = open, handle = handle, compose = compose}
"""
    original = wrapper.replace("ADAPTER", "internic.public-admin")
    (pack / "entry.lua").write_text(original.replace("TARGET", "hacker-elite:public-menu"), encoding="utf-8")
    (pack / "reloaded.lua").write_text(original.replace("TARGET", "public-form-variant:menu"), encoding="utf-8")
    (pack / "wrong-phase.lua").write_text(wrapper.replace("ADAPTER", "internic.public-menu")
                                         .replace("TARGET", "public-form-variant:menu"), encoding="utf-8")
    source = (base / menu["script"]).read_text(encoding="utf-8")
    marker = 'local title = prefix .. "title"'
    assert source.count(marker) == 1
    (pack / "menu-variant.lua").write_text(source.replace(marker, 'local title = "hacker-elite:public-service.stock-market.title"'),
                                  encoding="utf-8")
    write_json(pack / "manifest.json", manifest)
    for variant in ("reloaded", "wrong-phase"):
        manifest["views"]["entry"]["script"] = f"{variant}.lua"
        write_json(pack / f"{variant}.json", manifest)


def password_packs(root, base):
    reload_fixture(root, "passcode", routing=True)
    pack = root / "passcode"
    invalid = json.loads((pack / "routing.json").read_text())
    invalid["views"]["routes"]["script"] = "src/app/invalid.lua"
    write_json(pack / "bad-source.json", invalid)
    manifest = json.loads((pack / "replacement.json").read_text())
    manifest["views"]["passcode"]["script"] = "src/ui/screens/moving.lua"
    write_json(pack / "moving.json", manifest)
    (pack / "src/ui/screens/moving.lua").write_text("""
return {
  open = function() return "trial" end,
  handle = function() return "" end,
  compose = function()
    host.region("moving", 180, 245, 100, 12, "aim", "")
    host.slide(0, 100, 1000)
    host.input("moving", 10)
    return "form"
  end,
}
""")

    submission = json.loads((pack / "replacement.json").read_text())
    original = Path(submission["views"]["passcode"]["script"])
    submission["view_modules"] = {"password_layout": {"script": original.as_posix()}}
    submission["views"]["passcode"]["imports"] = ["password_layout"]
    for variant, poll in (("manual", 'return ""'),
                          ("bad-submit", 'host.command("submit", "unexpected"); return state')):
        script = original.with_name(variant + ".lua")
        (pack / script).write_text(f"""
local layout = (...).password_layout

local function compose(...)
    local result = layout.compose(...)
    host.password_submission()
    return result
end

local function handle(state, action, running, elapsed)
    if action == "poll" then
        assert(running and type(elapsed) == "number" and elapsed >= 0)
        {poll}
    end
    return layout.handle(state, action, running)
end

return {{open = layout.open, compose = compose, handle = handle}}
""", encoding="utf-8")
        submission["views"]["passcode"]["script"] = script.as_posix()
        write_json(pack / (variant + ".json"), submission)

    model = json.loads((base / "manifest.json").read_text())
    public_form_fixture(root, base, model)
    for name, choice in (("password-map-keep", "keep"), ("password-map-invalid", "unknown")):
        policy = view_pack(root, model["version"], name, "remote-page-map-handoff")
        (policy / "layout.lua").write_text(f"""
local function empty() return "" end
local function handle(source, destination, ...)
    assert(select("#", ...) == 0, "Navigation changed the legacy map handoff arguments")
    if source == "public-service" and destination == "internic.password" then
        return "{choice}"
    end
    if source == "links" and "{choice}" == "keep" then
        return "keep"
    end
    return "collapse"
end
return {{open = empty, compose = empty, handle = handle}}
""", encoding="utf-8")
    menu = model["views"]["public-menu"]
    source = (base / menu["script"]).read_text(encoding="utf-8")
    modules = {name: base / model["view_modules"][name]["script"] for name in menu["imports"]}
    for name, current, operation in (
        ("password-legacy-menu", "internic.password", "password"),
        ("password-cross-site-menu", "internic.password", "introversion.password"),
        ("admin-legacy-logs", "logs.read", "logs"),
        ("admin-wrong-records", "logs.read", "records.read"),
    ):
        pack = view_pack(root, model["version"], name, "public-menu", modules=modules)
        (pack / "layout.lua").write_text(public_menu_commands(source, {current: operation}), encoding="utf-8")

    alias = view_pack(root, model["version"], "internic-command", "public-menu", modules=modules)
    (alias / "layout.lua").write_text(public_menu_commands(source, {"menu": "office-log"}), encoding="utf-8")
    manifest = json.loads((alias / "manifest.json").read_text())
    manifest["views"]["command"] = {"script": "command.lua", "replaces": "hacker-elite:public-menu-command"}
    write_json(alias / "manifest.json", manifest)
    (alias / "command.lua").write_text("""
local function handle(site, phase, command)
    assert(site == "internic")
    if phase == "welcome" and command == "menu" then return "internic.public-menu" end
    if phase == "administration" and command == "office-log" then return "logs.read" end
    return ""
end
return {handle = handle}
""", encoding="utf-8")

    navigation = view_pack(root, model["version"], "internic-navigation", "public-menu-navigation")
    (navigation / "layout.lua").write_text("""
local function handle(site, requested, ...)
    assert(site == "internic")
    local offered = {}
    for _, operation in ipairs({...}) do offered[operation] = true end
    assert(offered[requested] and not offered["records.read"])
    if requested == "internic.public-menu" then return requested end
    if requested == "internic.directory" then
        assert(offered["internic.password"] and not offered["logs.read"])
        return "internic.password"
    end
    assert(requested == "menu" and not offered["internic.directory"])
    return "logs.read"
end
return {handle = handle}
""", encoding="utf-8")
    for name, destination in (
        ("password-direct-logs", "logs.read"),
        ("password-legacy-logs", "logs"),
        ("password-explicit-admin", "internic.public-admin"),
        ("password-invalid-landing", "resume-lan"),
        ("password-cross-site-landing", "bank.public-admin"),
    ):
        landing = view_pack(root, model["version"], name, "password-landing")
        (landing / "layout.lua").write_text(f'''local function empty() return "" end
        local function handle(site, scope, ...)
          local allowed = {{}}
          for _, choice in ipairs({{...}}) do allowed[choice] = true end
          assert(site == "internic" and scope == "standalone" and allowed.administration and allowed.logs)
          assert(not allowed["resume-lan"])
          return "{destination}"
        end
        return {{open = empty, compose = empty, handle = handle}}
        ''', encoding="utf-8")
    passcode = root / "passcode"
    landing_reload = json.loads((passcode / "manual.json").read_text())
    cue = "src/app/landing_cue.lua"
    landing_reload["views"]["cue"] = {"script": cue, "replaces": "hacker-elite:authentication-audio"}
    (passcode / cue).write_text("""
local function handle(method, site)
    assert(method == "password" and site == "internic")
    host.play("fixture-login.wav", 40)
    return ""
end
local function empty() return "" end
return {open = empty, compose = empty, handle = handle}
""", encoding="utf-8")
    for variant, provider in (("landing-invalid", "password-invalid-landing"),
                              ("landing-logs", "password-direct-logs")):
        script = f"src/app/{variant}.lua"
        shutil.copyfile(root / provider / "layout.lua", passcode / script)
        landing_reload["views"]["landing"] = {"script": script, "replaces": "hacker-elite:password-landing"}
        write_json(passcode / f"{variant}.json", landing_reload)

    original = behavior_script(base, 'world.authentication').read_text()
    for name in ['password-custom', 'password-denied', 'password-error']:
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest['dependencies'] = {'hacker-elite': model['version']}
        manifest['requires'].append('world-authentication-v10')
        declaration = copy.deepcopy(model['behaviors']['world.authentication'])
        declaration['script'] = 'scripts/flow.lua'
        manifest['behaviors'] = {'rule': declaration}
        manifest['replacements'] = {'hacker-elite:world.authentication': 'rule'}
        write_json(folder / 'manifest.json', manifest)
        source = original
        if name == 'password-custom':
            source = source.replace('code == host.password_code()', 'code == "Lua-password"').replace(
                'then host.grant("Admin", 1)', 'then host.grant("Lua Admin", 2)')
        elif name == 'password-denied':
            source = source.replace('        local threshold', '        if operation=="logs.read" then return false end\n        local threshold', 1)
        else:
            source = source.replace('password = function(code)', 'password = function(code) error("password-private-error")')
        (folder / 'scripts/flow.lua').write_text(source)


def profile_snapshot(profile):
    return {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profile.iterdir() if p.is_file()}


def desktop_scenarios(command, root, script, *, retail=None, restore=()):
    tests = Path(__file__).resolve().parent
    args = [*command, tests / "fixtures/view-packs", tests / "lua/scenarios" / script]
    if retail:
        args.extend(["windows-linux", retail])

    def run(*selection):
        result = subprocess.run([*args, *selection], capture_output=True, text=True, cwd=root, timeout=150)
        for marker in ("scenario-private-key", "fixture-market-code", "raw-private-password",
                       "password-private-error", "Lua-password"):
            assert marker not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)

    selected = sys.argv[sys.argv.index("--case") + 1] if "--case" in sys.argv else None
    run(*(["--case", selected] if selected else []))
    for name in restore:
        if retail or (selected and name != selected):
            continue
        profile = root / (name + "-profiles")
        before = profile_snapshot(profile)
        run("--resume", name)
        assert profile_snapshot(profile) == before, "Restoring a scenario wrote storage"
    copy_captures(root)


def service_cases(command, root, modes, secrets, *, fresh_only=()):
    selected = sys.argv[sys.argv.index("--case") + 1] if "--case" in sys.argv else None
    if selected is not None and selected not in modes:
        raise ValueError(f"Unknown case {selected}. Choose from {', '.join(modes)}")

    def run(step):
        result = subprocess.run([*command, step], cwd=root, capture_output=True, text=True, timeout=90)
        assert all(secret not in result.stdout + result.stderr for secret in secrets)
        assert result.returncode == 0, result.stderr

    completed = []
    for mode in modes if selected is None else [selected]:
        run(mode)
        profiles = root / (mode + "-profiles")
        if mode not in fresh_only:
            before = profile_snapshot(profiles)
            run(mode + "-restore")
            assert before and profile_snapshot(profiles) == before, "Service restore wrote storage"
        print(f"Passed {mode}")
        completed.append(profiles)
    return completed


def lan_priority_fixtures(root, base):
    manifest = json.loads((base / "manifest.json").read_text())
    version = manifest["version"]
    modules = {"update": base / manifest["views"]["desktop-update"]["script"]}
    for name, result in (("lan-update-priority", "true"), ("lan-invalid-priority", '"invalid"')):
        pack = view_pack(root, version, name, "desktop-update", modules=modules)
        (pack / "layout.lua").write_text("""
local default = (...).update
return {update = function(running, expanded, layout, remote_first)
    if remote_first then
        host.remote()
        host.lan()
        return "updated"
    end
    return default.update(running, expanded, layout, remote_first)
end}
""", encoding="utf-8")
        manifest_path = pack / "manifest.json"
        manifest = json.loads(manifest_path.read_text())
        manifest["views"]["priority"] = {
            "script": "priority.lua",
            "replaces": "hacker-elite:desktop-remote-presentation",
        }
        write_json(manifest_path, manifest)
        (pack / "priority.lua").write_text(f"""
return {{remote_first = function(kind)
    if kind == "file-server" then return {result} end
    return false
end}}
""", encoding="utf-8")


def lan_view_request_fixture(root, version):
    pack = view_pack(root, version, "lan-view-alias", "hud-lan-upgrade")
    (pack / "layout.lua").write_text('return {select = function() return "Network Cartographer" end}', encoding="utf-8")

    pack = view_pack(root, version, "lan-view-routing", "desktop-lan-view-request")
    (pack / "layout.lua").write_text("""
local function handle(modal, retained, remote)
    if modal then return "retained" end
    if retained then return "" end
    return remote and "remote" or "retained"
end
return {handle = handle}
""", encoding="utf-8")

    pack = view_pack(root, version, "lan-view-open-only", "desktop-lan-view-request")
    (pack / "layout.lua").write_text("""
local function handle(modal, retained, remote)
    if modal then return "" end
    if retained then return "retained:open" end
    return remote and "remote:open" or ""
end
return {handle = handle}
""", encoding="utf-8")

    pack = view_pack(root, version, "lan-view-disconnect-first", "desktop-shell-requests")
    (pack / "layout.lua").write_text("""
return {order = function()
    return "logoff toolbar connection-analysis notifications compact-map expanded-map lan-view"
end}
""", encoding="utf-8")


def menu_scenarios(command, root, script, *, base=None):
    reload_fixture(root, "shortcuts", routing=True)
    if script == "lan_menu.lua":
        lan_reload_fixture(root, base)
    desktop_scenarios(command, root, script)


def lan_reload_fixture(root, base):
    pack = root / "shortcuts"
    original = json.loads((pack / "original.json").read_text())
    for name, target, marker in (
        ("invalid-overlay", "lan-preview", "Rejected LAN preview"),
        ("invalid-challenge", "remote-challenges", "Rejected challenge page"),
    ):
        manifest = copy.deepcopy(original)
        script = f"{name}.lua"
        manifest["views"]["failed-reload"] = {"script": script, "replaces": "hacker-elite:" + target}
        (pack / script).write_text(f"""
local function empty() return "" end
return {{open = function() error("{marker}") end, compose = empty, handle = empty}}
""", encoding="utf-8")
        write_json(pack / f"{name}.json", manifest)

    for name, route in (("stay-on-exit", ""), ("invalid-exit", "unavailable")):
        manifest = copy.deepcopy(original)
        script = f"{name}.lua"
        manifest["views"]["remote-exit"] = {"script": script, "replaces": "hacker-elite:desktop-remote-exit"}
        (pack / script).write_text(
            f'return {{handle = function(intent) if intent == "menu" then return "{route}" end return "disconnect" end}}',
            encoding="utf-8",
        )
        write_json(pack / f"{name}.json", manifest)

    model = json.loads((base / "manifest.json").read_text())
    preview = model["views"]["lan-preview"]
    script = "lan_map_fixture.lua"
    shutil.copyfile(base / preview["script"], pack / script)
    modules = {name: model["view_modules"][name] for name in preview["imports"]}
    for name, call, marker in (
        ("invalid-opening", "open_map(...)", "Rejected retained map opening"),
        ("invalid-close", "host.close_map()", "Rejected retained map close"),
    ):
        failed = copy.deepcopy(original)
        for key, module in modules.items():
            target = pack / "src/ui/widgets" / f"{name}-{key}.lua"
            target.parent.mkdir(parents=True, exist_ok=True)
            source = (base / module["script"]).read_text(encoding="utf-8")
            assert source.count("    " + call) == 1
            target.write_text(source.replace("    " + call, f'    {call}\n    error("{marker}")'), encoding="utf-8")
            failed["view_modules"][key] = {**module, "script": target.relative_to(pack).as_posix()}
        failed["views"]["failed-map-action"] = {**preview, "script": script, "replaces": "hacker-elite:lan-preview"}
        write_json(pack / f"{name}.json", failed)

    original["views"]["page-first"] = {"script": "page_first.lua", "replaces": "hacker-elite:desktop-reload"}
    (pack / "page_first.lua").write_text("""
local function empty() return "" end
local function handle(shift, control, alt, ...)
    if shift and alt and not control then return "layers" end
    if shift or control or alt then return "" end
    local offered = {}
    for _, id in ipairs({...}) do offered[id] = true end
    assert(offered["lan-overlay"] and offered.page, "Expected distinct LAN and remote candidates")
    return "page"
end
return {open = empty, compose = empty, handle = handle}
""", encoding="utf-8")
    write_json(pack / "page-first.json", original)
    aliases = copy.deepcopy(original)
    aliases["views"]["page-first"]["script"] = "page_alias.lua"
    aliases["views"]["context"] = {
        "script": "context_reload.lua",
        "replaces": "hacker-elite:context-reload-registration",
    }
    (pack / "page_alias.lua").write_text("""
local function empty() return "" end
local function handle(shift, control, alt, ...)
    if shift and alt and not control then return "layers" end
    if shift or control or alt then return "" end
    local chosen = ""
    for _, id in ipairs({...}) do
        assert(id ~= "lan-overlay" and id ~= "page")
        if id == "challenge-layer" then chosen = id end
    end
    return chosen
end
return {open = empty, compose = empty, handle = handle}
""", encoding="utf-8")
    (pack / "context_reload.lua").write_text("""
return {resolve = function(owner, operation)
    if owner == "lan-overlay" then
        assert(operation == "lan.preview")
        return ""
    end
    if owner == "page" then
        assert(operation == "lan-main-server.challenges", operation)
        return "challenge-layer"
    end
    return owner
end}
""", encoding="utf-8")
    write_json(pack / "page-alias.json", aliases)
    aliases["views"]["context"]["script"] = "context_reload_conflict.lua"
    (pack / "context_reload_conflict.lua").write_text(
        'return {resolve = function() return "layers" end}', encoding="utf-8")
    write_json(pack / "page-conflict.json", aliases)

    visible = copy.deepcopy(original)
    visible["views"]["page-first"]["script"] = "page_visible_shortcuts.lua"
    visible["views"]["page-visibility"] = {
        "script": "page_visibility.lua",
        "replaces": "hacker-elite:context-page-reload-visibility",
    }
    (pack / "page_visible_shortcuts.lua").write_text("""
local function empty() return "" end
local function handle(shift, control, alt, ...)
    if shift and alt and not control then return "layers" end
    local target
    if control and not alt and not shift then target = "page" end
    if alt and not shift and not control then target = "lan-overlay" end
    for _, offered in ipairs({...}) do
        if offered == target then return target end
    end
    return ""
end
return {open = empty, compose = empty, handle = handle}
""", encoding="utf-8")
    (pack / "page_visibility.lua").write_text("""
return {eligible = function(owner, operation, expanded_map)
    if not expanded_map then return false end
    if owner == "lan-overlay" then return operation == "lan.preview" end
    return owner == "page" and operation == "lan-main-server.challenges"
end}
""", encoding="utf-8")
    write_json(pack / "page-visible.json", visible)
    broken_preview = json.loads((pack / "invalid-overlay.json").read_text())
    visible["views"]["failed-reload"] = broken_preview["views"]["failed-reload"]
    write_json(pack / "page-visible-invalid-overlay.json", visible)
    malformed = copy.deepcopy(visible)
    malformed["views"]["page-visibility"]["script"] = "page_visibility_invalid.lua"
    (pack / "page_visibility_invalid.lua").write_text(
        'return {eligible = function() return "invalid" end}', encoding="utf-8")
    write_json(pack / "page-visible-malformed.json", malformed)


if __name__ == '__main__':
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    font = Path(__file__).resolve().parent / 'fixtures/calendar-fallback.ttf'
    with tempfile.TemporaryDirectory(prefix='hacker élite public service ') as directory:
        root = Path(directory)
        prepare(root, base)
        shutil.copyfile(Path(__file__).parent / "lua/scenarios/public_services.lua", root / "public_services.lua")
        command = [str(binary), str(root), str(data), str(base), str(font)]
        if "--passwords" in sys.argv:
            retail = Path(sys.argv[sys.argv.index("--retail") + 1]).resolve(strict=True) if "--retail" in sys.argv else None
            password_packs(root, base)
            desktop_scenarios(command, root, "remote_password.lua", retail=retail,
                              restore=("password-default", "password-custom"))
            sys.exit(0)
        if '--lan-menu' in sys.argv:
            lan_priority_fixtures(root, base)
            lan_view_request_fixture(root, json.loads((base / "manifest.json").read_text())["version"])
            menu_scenarios(command, root, "lan_menu.lua", base=base)
            sys.exit(0)
        if '--mainframe-menu' in sys.argv:
            model = json.loads((base / "manifest.json").read_text())
            version = model["version"]
            entry_spec = model["entry"]
            modules = {name: base / model["view_modules"][name]["script"] for name in entry_spec["imports"]}
            for name, operation in (("legacy-challenge-entry", "challenges"),
                                    ("cross-site-challenge-entry", "criminal.challenges")):
                pack = view_pack(root, version, name, "entry", modules=modules)
                landings = pack / "remote_landings.lua"
                source = landings.read_text(encoding="utf-8")
                marker = 'mainframe = "mainframe.challenges"'
                assert source.count(marker) == 1
                landings.write_text(source.replace(marker, f'mainframe = "{operation}"'), encoding="utf-8")
                shutil.copyfile(base / entry_spec["script"], pack / "layout.lua")
            for name, destination in [("high-security-files", "files"), ("high-security-incompatible", "administration")]:
                landing = view_pack(root, version, name, "high-security-landing")
                (landing / "layout.lua").write_text(f'''local function empty() return "" end
                local function handle(site, ...)
                  local offered = {{}}
                  for _, option in ipairs({{...}}) do offered[option] = true end
                  assert(site == "mainframe" and offered["main-menu"] and offered.files and not offered.administration)
                  return "{destination}"
                end
                return {{open = empty, compose = empty, handle = handle}}
                ''', encoding="utf-8")
            entry = view_pack(root, version, "high-security-bad-entry", "high-security-entry")
            (entry / "layout.lua").write_text('''local function empty() return "" end
                local function handle(site, reason)
                  assert(site == "mainframe" and reason == "connection")
                  return "mainframe.userid"
                end
                return {open = empty, compose = empty, handle = handle}
                ''', encoding="utf-8")
            menu_scenarios(command, root, "mainframe_menu.lua")
            sys.exit(0)
        lan_preview_fixture(root)
        reception = root / "reception"
        index = json.loads((reception / "original.json").read_text())
        for name, view in (("index", "topic-index"), ("reader", "service-topic"),
                           ("grid", "signal-exercise"), ("mail", "personal-mail"),
                           ("router", "lan-status")):
            if name in ("mail", "router"):
                index = json.loads((reception / "original.json").read_text())
            source = view.replace("-", "_")
            index["views"][name] = {"script": f"src/ui/screens/{source}.lua", "replaces": "hacker-elite:" + view}
            write_json(reception / f"{name}.json", index)
            broken = copy.deepcopy(index)
            invalid = "incomplete" if name in ("grid", "router") else "failed"
            broken["views"][name]["script"] = f"src/ui/screens/{invalid}.lua"
            write_json(reception / f"bad-{name}.json", broken)
        hub = json.loads((reception / "router.json").read_text())
        hub["views"]["router"]["script"] = "src/ui/screens/shared_hub.lua"
        hub["views"]["preflight"] = {
            "script": "src/app/hub_preflight.lua", "replaces": "hacker-elite:lan-status-preflight",
        }
        router = (reception / "src/ui/screens/lan_status.lua").read_text(encoding="utf-8")
        router = router.replace(
            "local function handle(state, action)",
            """local function handle(state, action, phase, kind)
  if action == "admission" then
    assert(kind == "hub" and phase == "open")
    host.command("shared", "hub")
    return state
  end""",
        ).replace(
            '  host.text("messagescreen_subtitle", prefix .. "hub.subtitle"',
            """  if address == "" then assert(kind == "hub" and note == "" and count == 0) end
  local subtitle = address == "" and "subtitle" or "hub.subtitle"
  host.text("messagescreen_subtitle", prefix .. subtitle""",
        )
        router = router.replace(
            '  host.text("messagescreen_message", body',
            '  local body_id = address == "" and "fixture_hub_body" or "messagescreen_message"\n'
            '  host.text(body_id, body',
        ).replace(
            '  host.reveal(kind == "hub" and 1000 or 2000)',
            """  host.reveal(kind == "hub" and 1000 or 2000)
  if address == "" then
    host.text("fixture_hub_note", body, "clipped-body", 72, 390, 395, 60, "", "")
    host.reveal(2000)
  end""",
        )
        (reception / hub["views"]["router"]["script"]).write_text(router, encoding="utf-8")
        for variant, choice in (("hub-open", "open"), ("bad-hub-open", "pending")):
            script = f"src/app/{variant}.lua"
            (reception / script).write_text(f"""
return {{handle = function(kind, required)
  if kind == "hub" then
    assert(required == "")
    return "{choice}"
  end
  return ""
end}}
""", encoding="utf-8")
            hub["views"]["preflight"]["script"] = script
            write_json(reception / f"{variant}.json", hub)
        hub["views"]["preflight"]["script"] = "src/app/hub-open.lua"
        hub["views"]["router"]["script"] = "src/ui/screens/invalid_hub_region.lua"
        (reception / hub["views"]["router"]["script"]).write_text(router.replace(
            '    host.reveal(2000)',
            '    host.region("fixture_bad_region", 72, 460, 100, 25, "", "")',
        ), encoding="utf-8")
        write_json(reception / "bad-hub-region.json", hub)
        topic_navigation = json.loads((reception / "original.json").read_text())
        topic_navigation["views"]["topic-navigation"] = {
            "script": "src/app/topic_navigation.lua", "replaces": "hacker-elite:public-topic-navigation",
        }
        write_json(reception / "topic-navigation.json", topic_navigation)
        (reception / "src/app/topic_navigation.lua").write_text("""
local redirects = {
    andromeda = {charter = "directory"},
    introversion = {overview = "review"},
}

local function handle(site, phase, topic, action, argument, launch_ready)
    local routes = assert(redirects[site])
    assert(not launch_ready)
    if phase == "index" then
        assert(topic == "" and action == "topic")
        return assert(routes[argument])
    end
    assert(phase == "reader" and action == "menu" and argument == "")
    return "exercise"
end
return {handle = handle}
""", encoding="utf-8")
        mail_actions = json.loads((reception / "original.json").read_text())
        mail_actions["views"]["mail-actions"] = {
            "script": "src/app/mail_actions.lua", "replaces": "hacker-elite:personal-mail-actions",
        }
        write_json(reception / "mail-actions.json", mail_actions)
        (reception / "src/app/mail_actions.lua").write_text("""
local function handle(reading, action, argument)
    assert(not reading)
    if action == "view" then
        assert(argument == "10")
        host.view("20")
    elseif action == "cancel" then
        host.cancel(argument)
        host.parent()
    end
    return nil
end
return {handle = handle}
""", encoding="utf-8")
        mail_delivery = json.loads((reception / "original.json").read_text())
        mail_delivery["views"]["mail-delivery"] = {
            "script": "src/app/mail_delivery.lua", "replaces": "hacker-elite:personal-mail-delivery",
        }
        write_json(reception / "mail-delivery.json", mail_delivery)
        (reception / "src/app/mail_delivery.lua").write_text("""
local function handle(removed, reading, reader_pending)
    assert(removed == 1 and reading)
    return reader_pending and "list" or "keep-reader"
end
return {handle = handle}
""", encoding="utf-8")
        for scenario in ("service_topics.lua", "signal_exercise.lua", "personal_mail.lua", "lan_router.lua"):
            shutil.copyfile(Path(__file__).parent / "lua/scenarios" / scenario, root / scenario)
        alternate_topic_forms(root, base)
        action_failure_routes(root, base)
        if '--andromeda' in sys.argv:
            read_only_service_entry(command, root, 'andromeda')
            sys.exit(0)
        if '--plot-personal' in sys.argv:
            read_only_service_entry(command, root, 'plot-personal')
            sys.exit(0)
        topical_services = (
            ('introversion', 'project.read', 'studio-fixture-key'),
            ('protovision', 'games.browse', 'game-fixture-key'),
        )
        for site, operation, secret in topical_services:
            if '--' + site in sys.argv:
                topical_service_entry(command, root, base, site, operation, secret)
                copy_captures(root)
                sys.exit(0)
        if '--bank-opening' in sys.argv or '--stock-market' in sys.argv:
            shutil.copyfile(Path(__file__).parent / "lua/scenarios/registration.lua", root / "registration.lua")
            reload_fixture(root, "enroll", routing=True)
            pack = root / "enroll"
            manifest = json.loads((pack / "replacement.json").read_text())
            manifest["views"]["enroll"]["script"] = "src/ui/screens/unmasked.lua"
            write_json(pack / "unmasked.json", manifest)

            model = json.loads((base / "manifest.json").read_text())
            menu = model["views"]["public-menu"]
            source = (base / menu["script"]).read_text(encoding="utf-8")
            original = json.loads((pack / "original.json").read_text())
            modules = original.setdefault("view_modules", {})
            for name in menu["imports"]:
                module = model["view_modules"][name]
                target = pack / module["script"]
                target.parent.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(base / module["script"], target)
                modules[name] = module
            for name, bank, market in (
                ("legacy-registration-menu", "open-account", "register"),
                ("cross-site-registration-menu", "stock-market.registration", "bank.registration"),
            ):
                script = f"src/ui/screens/{name}.lua"
                routed = public_menu_commands(source, {"bank.registration": bank, "stock-market.registration": market})
                (pack / script).write_text(routed, encoding="utf-8")
                original["views"]["registration-menu"] = {
                    "script": script, "imports": menu["imports"], "replaces": "hacker-elite:public-menu",
                }
                write_json(pack / f"{name}.json", original)
            for name, bank, market in (
                ("redirect-public-navigation", "bank.contacts", "stock-market.public-welcome"),
                ("cross-site-public-navigation", "stock-market.registration", "bank.registration"),
            ):
                script = f"src/app/{name}.lua"
                (pack / script).write_text(f"""
local function handle(site, requested, ...)
    local offered = {{}}
    for _, operation in ipairs({{...}}) do offered[operation] = true end
    if site == "bank" then
        assert(requested == "bank.registration" and offered[requested] and offered["bank.contacts"])
        assert(not offered["stock-market.registration"])
        return "{bank}"
    end
    assert(site == "stock-market")
    if requested == "stock-market.public-menu" then
        assert(offered[requested] and not offered["stock-market.registration"])
        return requested
    end
    assert(requested == "stock-market.registration")
    assert(offered[requested] and offered["stock-market.public-welcome"] and not offered["bank.registration"])
    return "{market}"
end
return {{handle = handle}}
""", encoding="utf-8")
                replacement = json.loads((pack / "original.json").read_text())
                replacement["views"]["public-navigation"] = {
                    "script": script, "replaces": "hacker-elite:public-menu-navigation",
                }
                write_json(pack / f"{name}.json", replacement)
            for name, body in {
                "stay-at-registration": 'assert(phase == "editing"); return ""',
                "cross-site-registration-exit": 'return service == "bank" and "stock-market.public-menu" or "bank.public-menu"',
                "continue-to-public-menu": 'assert(phase == "confirmed"); return public',
            }.items():
                script = f"src/app/{name}.lua"
                (pack / script).parent.mkdir(parents=True, exist_ok=True)
                (pack / script).write_text(f'''
local function handle(service, phase, requested, public, account)
    assert(requested == "" and public == service .. ".public-menu")
    if phase == "editing" then assert(account == nil) end
    if phase == "confirmed" then assert(account ~= nil) end
    {body}
end
local function empty() return "" end
return {{open = empty, compose = empty, handle = handle}}
''', encoding="utf-8")
                replacement = json.loads((pack / "original.json").read_text())
                replacement["views"]["registration-navigation"] = {
                    "script": script, "replaces": "hacker-elite:account-registration-navigation",
                }
                write_json(pack / f"{name}.json", replacement)
        if '--bank-opening' in sys.argv:
            folder = root / 'bank-opening-custom'
            manifest = gameplay_pack(folder)
            model = json.loads((base / 'manifest.json').read_text())
            manifest['dependencies'] = {'hacker-elite': model['version']}
            declaration = copy.deepcopy(model['behaviors']['world.bank-account-opening'])
            declaration['script'] = 'scripts/opening.lua'
            manifest['behaviors'] = {'opening': declaration}
            manifest['replacements'] = {'hacker-elite:world.bank-account-opening': 'opening'}
            write_json(folder / 'manifest.json', manifest)
            (folder / 'scripts/opening.lua').write_text(
                'return {register=function(_, password, confirmation)\n'
                '  if password ~= confirmation then return false end\n'
                '  host.accept("Alternate holding", password, 7, 75, 4)\n'
                '  return true\nend}\n')
            for profiles in service_cases(command, root, ("bank-opening", "bank-opening-custom"),
                                          ["reserve-bank-fixture-password"]):
                body = max((json.loads(p.read_bytes()[8:-4]) for p in profiles.glob('Agent.state[01]')),
                           key=lambda entry: entry['state']['generation'])
                assert body['version'] >= 97
            sys.exit(0)
        if '--stock-market' in sys.argv or '--market-menus' in sys.argv:
            folder = root / 'stock-restricted'
            manifest = gameplay_pack(folder)
            model = json.loads((base / 'manifest.json').read_text())
            manifest['dependencies'] = {'hacker-elite': model['version']}
            manifest['requires'].append('world-authentication-v10')
            declaration = copy.deepcopy(model['behaviors']['world.authentication'])
            declaration['script'] = 'scripts/flow.lua'
            recovery = copy.deepcopy(model['behaviors']['world.stock-market'])
            recovery['script'] = 'scripts/recovery.lua'
            manifest['behaviors'] = {'rule': declaration, 'market': recovery}
            manifest['replacements'] = {'hacker-elite:world.authentication': 'rule',
                                        'hacker-elite:world.stock-market': 'market'}
            write_json(folder / 'manifest.json', manifest)
            source = behavior_script(base, 'world.authentication').read_text()
            marker = '        local threshold\n'
            assert source.count(marker) == 1
            (folder / 'scripts/flow.lua').write_text(source.replace(marker,
                '        if host.computer_role() == "stock-market" and (operation == "stocks.browse" or '
                'operation == "logs.read") then return false end\n' + marker))
            (folder / 'scripts/recovery.lua').write_text(
                'return {recover_market = function() return "10.20.30.51" end}\n')
            if '--market-menus' in sys.argv:
                market_menus(command, root, model['version'])
                sys.exit(0)
            folder = root / 'stock-registration-custom'
            manifest = gameplay_pack(folder)
            manifest['dependencies'] = {'hacker-elite': model['version']}
            registration = copy.deepcopy(model['behaviors']['world.stock-market-registration'])
            registration['script'] = 'scripts/registration.lua'
            manifest['behaviors'] = {'registration': registration}
            manifest['replacements'] = {'hacker-elite:world.stock-market-registration': 'registration'}
            write_json(folder / 'manifest.json', manifest)
            (folder / 'scripts/registration.lua').write_text('''
return { register = function(name, password, confirmation)
    if password ~= confirmation then return false end
    host.accept("Lua market user", "selected-market-key", 6)
    return true
end }
''')
            shutil.copyfile(Path(__file__).parent / "lua/scenarios/stock_market.lua", root / "stock_market.lua")
            reload_fixture(root, "ticker", routing=True)
            ticker = root / 'ticker'
            navigation = json.loads((ticker / 'replacement.json').read_text())
            navigation['views']['ticker']['script'] = 'src/ui/screens/navigation.lua'
            write_json(ticker / 'navigation.json', navigation)
            selection = json.loads((ticker / 'original.json').read_text())
            selection['views']['selection'] = {
                'script': 'quote_selection.lua', 'replaces': 'hacker-elite:stock-quote-selection',
            }
            write_json(ticker / 'selection.json', selection)
            (ticker / 'quote_selection.lua').write_text('''
return {select = function(count, first, last, filter)
    assert(first == 1 and last == 3 and filter == "")
    for index = 1, count do
        if host.name(index) == "Market Fixture 115" then
            host.include(index)
            return nil
        end
    end
    error("Missing quote fixture")
end}
''')
            selection['views']['selection']['script'] = 'bad_selection.lua'
            write_json(ticker / 'bad-selection.json', selection)
            (ticker / 'bad_selection.lua').write_text('''
return {select = function(count, first, last)
    for index = 1, count do
        local kind = host.company_type(index)
        if kind >= first and kind <= last then
            host.include(index)
            host.include(index)
        end
    end
    return nil
end}
''')
            folder = root / 'stock-trading-custom'
            manifest = gameplay_pack(folder)
            manifest['dependencies'] = {'hacker-elite': model['version']}
            trade = copy.deepcopy(model['behaviors']['world.stock-market-trade'])
            trade['script'] = 'scripts/trade.lua'
            manifest['behaviors'] = {'trade': trade}
            manifest['replacements'] = {'hacker-elite:world.stock-market-trade': 'trade'}
            write_json(folder / 'manifest.json', manifest)
            (folder / 'scripts/trade.lua').write_text('''
return { trade = function(buy, shares, paid, quote)
    if not buy then return "no-shares" end
    host.settle(shares + 4, paid + 200, -200)
    return "executed"
end }
''')
            browse = ("stock-default", "stock-restricted")
            modes = (*browse, "stock-registration", "stock-registration-custom", "stock-trading", "stock-trading-custom")
            service_cases(command, root, modes, ["fixture-market-code", "selected-market-key"], fresh_only=browse)
            sys.exit(0)
        if '--lan-scan' in sys.argv or '--lan-probe' in sys.argv:
            tool = 'scan' if '--lan-scan' in sys.argv else 'probe'
            lan_tool_entry([str(binary), str(root), str(data), str(base), str(font)], root, base, tool)
            copy_captures(root)
            sys.exit(0)
        if '--lan' in sys.argv:
            lan_router_entry([str(binary), str(root), str(data), str(base), str(font)], root)
            copy_captures(root)
            sys.exit(0)
        if '--retail' not in sys.argv:
            read_only_service_entry(command, root, 'andromeda')
            read_only_service_entry(command, root, 'plot-personal')
            fixed_notice_entry(command, root, base)
            for site, operation, secret in topical_services:
                topical_service_entry(command, root, base, site, operation, secret)
        classifier = view_pack(root, "0.1.0", "service-classification", "public-service-kind")
        (classifier / "layout.lua").write_text("""
local function empty() return "" end
local function handle(bank, role)
    if role == "internic" then return "stock-market" end
    return bank ~= "" and bank or role
end
return {open = empty, compose = empty, handle = handle}
""", encoding="utf-8")
        reload_fixture(root, "bulletin")
        retail = [str(Path(sys.argv[sys.argv.index('--retail') + 1]).resolve(strict=True))] if '--retail' in sys.argv else []
        result = subprocess.run([str(binary), str(root), str(data), str(base), str(font), *retail],
            cwd=root, capture_output=True, text=True, timeout=180)
        print(result.stdout, end='', flush=True)
        assert 'public-service-private-key' not in result.stdout + result.stderr
        assert 'raw-private-password' not in result.stdout + result.stderr
        assert 'password-private-error' not in result.stdout + result.stderr
        assert result.returncode == 0, result.stderr
        saved = {p: (p.read_bytes(), p.stat().st_mtime_ns)
                 for name in ['access-terminal', 'empty', 'unknown']
                 for p in (root / (name + '-profiles')).iterdir() if p.is_file()}
        restored = subprocess.run([str(binary), str(root), str(data), str(base), str(font), 'restore'],
            cwd=root, capture_output=True, text=True, timeout=90)
        print(restored.stdout, end='', flush=True)
        assert 'public-service-private-key' not in restored.stdout + restored.stderr
        assert 'raw-private-password' not in restored.stdout + restored.stderr
        assert 'password-private-error' not in restored.stdout + restored.stderr
        assert restored.returncode == 0, restored.stderr
        assert {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in saved} == saved, 'Service restore wrote storage'
        copy_captures(root)
