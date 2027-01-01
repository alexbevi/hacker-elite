# SPDX-License-Identifier: GPL-3.0-or-later
"""Captured mainframe entry, private route, child returns and menu publication."""
import argparse
import copy
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from catalog_fixture import message, write_json
from catalog_selection_fixture import translation_fixture
from gameplay_pack_fixture import behavior_script, gameplay_pack
from public_service_entry import prepare
from tiff_probe import tiff
from view_fixture import challenge_child_routes, lan_preview_fixture, reload_fixture, view_pack


def voice_analyser_controls(root):
    for suffix in ['', '_h', '_c']:
        (root / f'graphics/software/play{suffix}.tif').write_bytes(tiff(15, 15, 3, bytes([50, 120, 130]) * 225))


def selected_lan_cases(arguments):
    parser = argparse.ArgumentParser(add_help=False, allow_abbrev=False,
                                     usage='%(prog)s BINARY DATA BASE (--lan-force | --lan-subnet) [--case CASE]')
    groups = parser.add_mutually_exclusive_group()
    groups.add_argument('--lan-force', dest='cases', action='store_const', const=(
        'lan-force', 'lan-force-restore', 'lan-force-denied', 'lan-force-error',
        'lan-force-redial', 'lan-force-public-redial', 'lan-force-phase-redial'))
    groups.add_argument('--lan-subnet', dest='cases', action='store_const', const=(
        'lan-generated-subnet', 'lan-generated-subnet-refused', 'lan-spoof-lan-redial', 'lan-spoof-public-redial',
        'lan-spoof-work-redial', 'lan-spoof-work-error',
        'lan-probe-redial', 'lan-probe-redial-public', 'lan-probe-redial-legacy', 'lan-probe-redial-custom',
        'lan-hop-default', 'lan-hop-custom', 'lan-hop-error'))
    parser.add_argument('--case')
    selection, remaining = parser.parse_known_args(arguments)
    if selection.case is None:
        return selection.cases
    if not selection.cases or remaining:
        parser.error('--case requires a single --lan-force or --lan-subnet group')
    if selection.case not in selection.cases:
        parser.error(f'unknown case {selection.case!r}. Choose from {", ".join(selection.cases)}')
    if selection.case == 'lan-force-restore':
        return ('lan-force', 'lan-force-restore')
    return (selection.case,)


def replacement(root, base, name, sources):
    model = json.loads((base / 'manifest.json').read_text())
    folder = root / name
    manifest = gameplay_pack(folder)
    manifest['dependencies'] = {'hacker-elite': model['version']}
    manifest['behaviors'], manifest['replacements'] = {}, {}
    for target, feature, source in sources:
        key = target.split('.')[-1]
        if feature not in manifest['requires']:
            manifest['requires'].append(feature)
        if target == 'world.central-mainframe':
            manifest['requires'].append('computer-revelation-v1')
        declaration = copy.deepcopy(model['behaviors'][target])
        if target in ('world.high-security-monitor', 'world.agent-roster-order'):
            declaration.pop('imports')
        declaration['script'] = f'scripts/{key}.lua'
        manifest['behaviors'][key] = declaration
        manifest['replacements']['hacker-elite:' + target] = key
        (folder / declaration['script']).write_text(source)
    write_json(folder / 'manifest.json', manifest)


if __name__ == '__main__':
    binary, data, base = [Path(value).resolve() for value in sys.argv[1:4]]
    lan_cases = selected_lan_cases(sys.argv[4:])
    with tempfile.TemporaryDirectory(prefix='he mainframe access é ') as directory:
        root = Path(directory)
        prepare(root, base)
        shutil.copyfile(Path(__file__).parent / "lua/scenarios/voice.lua", root / "voice.lua")
        font = Path(__file__).parent / 'fixtures/calendar-fallback.ttf'
        if '--agent-directory' in sys.argv:
            for name, body in (
                ('agent-directory-custom', 'host.schedule_scene(date + 9, 30, 2)'),
                ('agent-directory-failure', 'host.schedule_scene(date + 9, 30, 2); error("after schedule")'),
            ):
                rules = [('world.agent-directory-launch', 'agent-directory-launch-v1',
                          'return {open=function(date) ' + body + '; return nil end}')]
                if name == 'agent-directory-custom':
                    rules.append(('software.launch', 'software-launch-v1',
                                  'return {select=function(title) '
                                  'return title == "Pack_Agent_List" and "agent-directory" or "legacy" end}'))
                replacement(root, base, name, rules)
            for name, body in (
                ('agent-directory-projection', """
for i = 1, count do
  host.row(i, host.handle(i) == "Aardvark" and "readable" or "concealed")
end
"""),
                ('agent-directory-projection-player', """
local player
for i = 1, count do
  if host.player(i) then player = i else host.row(i, "concealed") end
end
host.row(player, "readable")
"""),
                ('agent-directory-projection-incomplete', 'host.row(1, "concealed")'),
            ):
                rules = [
                    ('world.agent-directory', 'agent-directory-projection-v1',
                     'return {project=function(count) ' + body + '; return nil end}'),
                ]
                if name == 'agent-directory-projection':
                    rules.append(('world.agent-roster-order', 'agent-roster-order-v1', """
return {run = function(count)
  for i = count, 1, -1 do host.visit(i) end
  return nil
end}
"""))
                replacement(root, base, name, rules)
            model = json.loads((base / 'manifest.json').read_text())
            for name, effect, selection in (
                ('agent-directory-startup-skip', '', 'keep-previous'),
                ('agent-directory-startup-invalid', 'host.open_directory()', 'invalid'),
                ('agent-directory-startup-duplicate', 'host.open_directory(); host.open_directory()', 'keep-selection'),
            ):
                replacement(root, base, name, [('tasks.startup', 'task-startup-v1', f"""
return {{prepare = function(title, has_previous, opens_directory)
  assert(title == "Uplink_Agent_List" and has_previous and opens_directory)
  {effect}
  return "{selection}"
end}}
""")])
            target = 'agent-directory-window'
            layout = (base / model['views'][target]['script']).read_text()
            for name, candidate in (
                ('agent-directory-view', layout.replace('page_size = 8', 'page_size = 2')
                 .replace('"title", 285, 142', '"title", 335, 142')
                 .replace('"next", 411, 374', '"next", 435, 374')),
                ('agent-directory-invalid-view', layout.replace('    label(id, "title", 285, 142, 325, 25)',
                                                                '    error("fixture layout rejection")')),
            ):
                folder = view_pack(root, model['version'], name, target)
                (folder / 'layout.lua').write_text(candidate)
                if name == 'agent-directory-view':
                    manifest = json.loads((folder / 'manifest.json').read_text())
                    for phase, script in (
                        ('moved', candidate.replace('"title", 335, 142', '"title", 350, 142')
                         .replace('page_size = 2', 'page_size = 3')),
                        ('rejected', candidate.replace('    return "window"', '    error("fixture Directory reload")')),
                    ):
                        manifest['views']['window']['script'] = f'{phase}.lua'
                        write_json(folder / f'{phase}.json', manifest)
                        (folder / f'{phase}.lua').write_text(script)
            shutil.copyfile(Path(__file__).parent / 'lua/scenarios/agent_directory.lua', root / 'agent_directory.lua')
            for mode in ('agent-directory', 'agent-directory-restore', 'agent-directory-many',
                         'agent-directory-custom', 'agent-directory-failure', 'agent-directory-legacy',
                         'agent-directory-startup-skip', 'agent-directory-startup-invalid',
                         'agent-directory-startup-duplicate',
                         'agent-directory-view', 'agent-directory-invalid-view', 'agent-directory-projection',
                         'agent-directory-projection-player', 'agent-directory-projection-incomplete'):
                result = subprocess.run([str(binary), str(data), str(base), str(root), str(font), mode],
                                        text=True, capture_output=True, timeout=120)
                assert result.returncode == 0, result.stderr
            sys.exit(0)
        if '--lan-force' in sys.argv:
            with (root / 'graphics/theme.txt').open('a') as theme:
                theme.write('ButtonNormalA 0.15 0.2 0.25\nButtonNormalB 0.15 0.2 0.25\n'
                            'ButtonHighlightedA 0.5 0.6 0.7\nButtonHighlightedB 0.5 0.6 0.7\n')
            replacement(root, base, 'lan-force-denied', [('tasks.lan-force', 'lan-force-v1', """
                return {required=function() return 25 end,
                    advance=function(required, completed, units) return math.min(required, completed + units) end,
                    succeeds=function() return false end}
            """)])
            shutil.copyfile(Path(__file__).parent / 'lua/scenarios/lan_force_work.lua', root / 'lan_force_work.lua')
            replacement(root, base, 'lan-force-phase-redial', [
                ('tasks.lan-force', 'lan-force-v1', '''
                    local last_work
                    return {
                        required = function() return 120 end,
                        advance = function(required, completed, units)
                            last_work = math.min(required, completed + units)
                            return last_work
                        end,
                        succeeds = function()
                            assert(last_work == 100)
                            return true
                        end,
                    }
                '''),
                ('tasks.lan-force-flow', 'lan-force-flow-v1', '''
                    return { choose = function(required, completed, version, locked, dormant)
                        assert(required == 120 and version == 1 and locked and dormant)
                        if completed < 100 then return "continue" end
                        return host.succeeds() and "succeeded" or "failed"
                    end }
                '''),
            ])
            replacement(root, base, 'lan-force-error', [('world.lan-pursuit', 'lan-pursuit-v1', """
                return {advance=function() error("fixture wake failure") end,
                    investigation_date=function(date) return date + 1 end}
            """)])
            for mode in lan_cases:
                result = subprocess.run([str(binary), str(data), str(base), str(root), str(font), mode],
                                        text=True, capture_output=True, timeout=120)
                assert result.returncode == 0, result.stderr
            sys.exit(0)
        if '--lan-status-nodes' in sys.argv:
            shutil.copyfile(Path(__file__).parent / "lua/scenarios/lan_status.lua", root / "lan_status.lua")
            name = 'lan-status-nodes'
            replacement(root, base, name, [('world.lan', 'lan-factory-v1', """
                return {lan_computer=function(company)
                    local address = "77.8.9.10"
                    host.computer(address, company .. " Services LAN", company,
                        "hacker-elite:world.computer.lan", "hacker-elite:world.company.name",
                        45, 99, false, 1, true, 64, 5, 9, 0, true, true)
                    host.bank(address, 16)
                    host.lan(address)
                    host.lan_node(address, "router", 0, 0, 2, 0, 1, "")
                    host.lan_node(address, "hub", 150, 0, 2, 0, 1, "")
                    host.lan_node(address, "session-key-server", 300, 0, 2, 0, 1, "")
                    host.lan_node(address, "fax-printer", 450, 0, 2, 0, 1, "")
                    host.lan_node(address, "fax-printer", 600, 0, 2, 0, 1, "")
                    host.lan_fax_note(address, 3, "org.example.flow:fixture.fax-shift-note")
                    for from = 0, 3 do host.lan_link(address, from, from + 1, 3, 0, 1) end
                    return address
                end}
            """)])
            catalog_path = root / name / 'locales/en.json'
            catalog = json.loads(catalog_path.read_text())
            key = 'fixture.fax-shift-note'
            catalog['messages'][key] = message('Shift note: Réseau review at 09:20.')
            write_json(catalog_path, catalog)

            def run(mode):
                result = subprocess.run([str(binary), str(data), str(base), str(root), str(font), mode],
                                        text=True, capture_output=True, timeout=120)
                assert result.returncode == 0, result.stderr

            run(name)
            profiles = root / (name + '-profiles')
            saved = {path: path.read_bytes() for path in profiles.iterdir() if path.is_file()}
            wire = max((json.loads(path.read_bytes()[8:-4]) for path in profiles.glob('Agent.state[01]')),
                       key=lambda record: record['state']['generation'])
            lan = next(computer['lan_topology'] for computer in wire['state']['company_world']['computers']
                       if computer['address'] == '77.8.9.10')
            assert wire['version'] >= 135
            assert [node['kind'] for node in lan['nodes']][-5:] == [
                'session-key-server', 'fax-printer', 'fax-printer', 'file-server', 'hub']
            assert lan['nodes'][3]['authored_note'] == "Check the dispatch register."
            catalog['messages'][key] = message('Revised shift note: Réseau review at 10:30.')
            write_json(catalog_path, catalog)
            run(name + '-restore')
            assert {path: path.read_bytes() for path in profiles.iterdir() if path.is_file()} == saved
            sys.exit(0)
        if '--lan-log-server' in sys.argv:
            factory = ('world.lan', 'lan-factory-v1', """
                return {lan_computer=function(company)
                    local address = "77.8.9.10"
                    host.computer(address, company .. " Log Lab", company,
                        "hacker-elite:world.computer.lan", "hacker-elite:world.company.name",
                        45, 99, false, 1, true, 64, 5, 9, 0, true, true)
                    host.bank(address, 16)
                    host.lan(address)
                    host.lan_node(address, "router", 0, 0, 2, 0, 1, "")
                    host.lan_node(address, "hub", 150, 0, 2, 0, 1, "")
                    host.lan_node(address, "log-server", 300, 0, 2, 0, 1, "fixture-log-code")
                    host.lan_link(address, 0, 1, 3, 0, 1)
                    host.lan_link(address, 1, 2, 3, 0, 1)
                    return address
                end}
            """)
            replacement(root, base, 'lan-log-server', [factory])
            def run(mode):
                result = subprocess.run([str(binary), str(data), str(base), str(root), str(font), mode],
                                        text=True, capture_output=True, timeout=120)
                assert 'fixture-log-code' not in result.stdout + result.stderr
                assert result.returncode == 0, result.stderr
            run('lan-log-server')
            profiles = root / 'lan-log-server-profiles'
            saved = {path: path.read_bytes() for path in profiles.iterdir() if path.is_file()}
            wire = max((json.loads(path.read_bytes()[8:-4]) for path in profiles.glob('Agent.state[01]')),
                       key=lambda record: record['state']['generation'])
            lan = next(computer['lan_topology'] for computer in wire['state']['company_world']['computers']
                       if computer['address'] == '77.8.9.10')
            assert [node['kind'] for node in lan['nodes']][-2:] == ['log-server', 'file-server']
            run('lan-log-server-restore')
            assert {path: path.read_bytes() for path in profiles.iterdir() if path.is_file()} == saved
            run('lan-log-server-rollback')
            authentication = behavior_script(base, 'world.authentication').read_text()
            allow_logs = 'threshold = operation == "logs.read" and 1 or nil'
            assert authentication.count(allow_logs) == 1
            replacement(root, base, 'lan-log-server-denied', [
                factory,
                ('world.authentication', 'world-authentication-v10',
                 authentication.replace(allow_logs, 'return false')),
            ])
            run('lan-log-server-denied')
            sys.exit(0)
        if '--lan-main-server-guard' in sys.argv:
            name = 'lan-main-server-guard'
            voice_analyser_controls(root)
            (root / 'graphics/software/dec.tif').write_bytes(tiff(20, 15, 3, bytes([20, 120, 200]) * 300))
            replacement(root, base, name, [('world.lan', 'lan-factory-v1', """
                return {lan_computer=function(company)
                    local address = "77.8.9.10"
                    host.computer(address, company .. " Guard Lab", company,
                        "hacker-elite:world.computer.lan", "hacker-elite:world.company.name",
                        10, 20, false, 1, true, 64, 5, 9, 0, true, true)
                    host.bank(address, 10)
                    host.password_challenge(address, "server-code", 500)
                    host.challenges(address)
                    host.challenge(address, "password", 10)
                    host.challenge(address, "voice", 10)
                    host.lan(address)
                    host.lan_node(address, "router", 0, 0, 2, 0, 1, "")
                    host.lan_node(address, "hub", 165, 0, 2, 0, 1, "")
                    host.lan_node(address, "main-server", 330, 0, 1, 0, 1, "")
                    host.lan_node(address, "authentication", 0, 135, 2, 0, 1, "")
                    host.lan_node(address, "lock", 0, 270, 2, 0, 1, "")
                    host.lan_node(address, "authentication", 165, 135, 2, 0, 1, "")
                    host.lan_node(address, "lock", 165, 270, 0, 0, 1, "")
                    host.lan_node(address, "terminal", 330, 270, 0, 0, 1, "lab-file")
                    host.lan_lock_state(address, 4, true, false)
                    host.lan_lock_state(address, 6, true, true)
                    host.lan_authentication(address, 3, "first-code", 10, 10, 4, -1, -1)
                    host.lan_authentication(address, 5, "second-code", 10, 10, 6, -1, -1)
                    host.lan_main_server_guards(address, 2, 4, -1, 6)
                    host.lan_link(address, 0, 1, 3, 0, 1)
                    host.lan_link(address, 1, 2, 3, 0, 1)
                    host.lan_link(address, 1, 3, 3, 0, 1)
                    host.lan_link(address, 1, 5, 3, 0, 1)
                    host.lan_link(address, 3, 4, 3, 0, 1)
                    host.lan_link(address, 5, 6, 3, 0, 1)
                    host.lan_link(address, 2, 7, 0, 0, 1)
                    return address
                end}
            """)])
            result = subprocess.run([str(binary), str(data), str(base), str(root), str(font), name],
                                    text=True, capture_output=True, timeout=120)
            assert result.returncode == 0, result.stderr
            profiles = root / (name + '-profiles')

            def replay(suffix):
                saved = {path: path.read_bytes() for path in profiles.iterdir() if path.is_file()}
                restored = subprocess.run([str(binary), str(data), str(base), str(root), str(font), name + suffix],
                                          text=True, capture_output=True, timeout=120)
                assert restored.returncode == 0, restored.stderr
                assert {path: path.read_bytes() for path in profiles.iterdir() if path.is_file()} == saved

            replay('-open-restore')
            profiles.rename(root / (name + '-profiles-all-open'))
            (root / (name + '-profiles-one-guard')).rename(profiles)
            replay('-restore')
            sys.exit(0)
        if '--lan-radio' in sys.argv or '--lan-generated' in sys.argv:
            shutil.copyfile(Path(__file__).parent / "lua/scenarios/lan_radio.lua", root / "lan_radio.lua")
        if '--lan-modem' in sys.argv or '--lan-generated' in sys.argv:
            shutil.copyfile(Path(__file__).parent / "lua/scenarios/lan_modem.lua", root / "lan_modem.lua")
        if any(flag in sys.argv for flag in ('--lan-radio', '--lan-locks', '--lan-bridge', '--lan-modem', '--lan-generated')):
            if '--lan-modem' in sys.argv:
                lan_preview_fixture(root)
            else:
                reload_fixture(root, "reception")
            pack = root / "reception"
            for name, target, script in (("radio", "lan-radio", "lan_radio"), ("bad-radio", "lan-radio", "invalid_radio"),
                                         ("access", "lan-status", "lan_access"), ("bad-access", "lan-status", "incomplete"),
                                         ("bad-field", "remote-password", "incomplete")):
                manifest = json.loads((pack / "original.json").read_text())
                manifest["views"]["replacement"] = {"script": f"src/ui/screens/{script}.lua",
                                                    "replaces": f"hacker-elite:{target}"}
                write_json(pack / f"{name}.json", manifest)
        if '--lan-modem' in sys.argv or '--lan-generated' in sys.argv:
            source = (pack / "src/ui/screens/lan_access.lua").read_text()
            for name, statement in (
                ("defer-modem", 'if button == "modem" then destination = "status" end'),
                ("defer-reset", 'if flag and button == "modem" then destination = "status" end'),
                ("bad-arrival", 'if button == "modem" then destination = "retain" end'),
                ("bad-reset-rule", 'if flag and button == "modem" then error("fixture rejected LAN reset") end'),
            ):
                script = name + ".lua"
                (pack / "src/ui/screens" / script).write_text(
                    source.replace('    host.command(destination, "")', f'    {statement}\n    host.command(destination, "")')
                )
                manifest = json.loads((pack / "access.json").read_text())
                manifest["views"]["replacement"]["script"] = f"src/ui/screens/{script}"
                write_json(pack / f"{name}.json", manifest)
        if '--lan-generated' in sys.argv:
            model = json.loads((base / "manifest.json").read_text())
            preview = model["views"]["lan-preview"]
            layout = (base / preview["script"]).read_text(encoding="utf-8")
            manifest = json.loads((pack / "original.json").read_text())
            modules = {name: model["view_modules"][name] for name in preview["imports"]}
            manifest.setdefault("view_modules", {}).update(modules)
            for module in modules.values():
                target = pack / module["script"]
                target.parent.mkdir(parents=True, exist_ok=True)
                navigation = (base / module["script"]).read_text(encoding="utf-8")
                opening = "    open_map(...)"
                assert navigation.count(opening) == 1
                navigation = navigation.replace(opening, """
    local current, selected, inspected, entry, tail, resetting = ...
    if resetting then
      assert(current == entry and selected == entry and tail == entry and host.node_in_path(entry))
      assert(inspected ~= entry and not host.node_in_path(inspected))
      host.open_map(inspected, entry, inspected, false)
      return state
    end
    open_map(...)""".lstrip("\n"))
                target.write_text(navigation, encoding="utf-8")
                invalid = "src/ui/widgets/invalid_reset_opening.lua"
                (pack / invalid).write_text(navigation.replace(
                    "      host.open_map(inspected, entry, inspected, false)",
                    '      host.open_map(inspected, entry, inspected, false)\n      error("Fixture rejected reset opening")',
                ), encoding="utf-8")
                manifest["view_modules"]["invalid_reset_opening"] = {"script": invalid}
                invalid_action = "src/ui/widgets/invalid_reset_action.lua"
                action = "    if path_length > 1 then host.reset_path() end"
                assert navigation.count(action) == 1
                (pack / invalid_action).write_text(navigation.replace(
                    action, action + '\n    error("Fixture rejected reset action")',
                ), encoding="utf-8")
                manifest["view_modules"]["invalid_reset_action"] = {"script": invalid_action}
            for name, imports, code in (
                ("reset-opening", preview["imports"], layout),
                ("bad-reset-action", ["invalid_reset_action"],
                 layout.replace("(...).lan_navigation", "(...).invalid_reset_action")),
                ("bad-reset-opening", ["invalid_reset_opening"],
                 layout.replace("(...).lan_navigation", "(...).invalid_reset_opening")),
            ):
                script = f"src/ui/screens/{name}.lua"
                (pack / script).write_text(code, encoding="utf-8")
                manifest["views"]["reset-map"] = {
                    **preview, "script": script, "imports": imports, "replaces": "hacker-elite:lan-preview"
                }
                write_json(pack / f"{name}.json", manifest)
        if '--lan-radio' in sys.argv:
            source = (pack / "src/ui/screens/lan_access.lua").read_text()
            invalid = source.replace('local variant = variants[flag][button]',
                                     'local variant = flag ~= "pending" and variants[flag][button]')
            (pack / "src/ui/screens/invalid_admission.lua").write_text(invalid)
            manifest = json.loads((pack / "access.json").read_text())
            manifest["views"]["replacement"]["script"] = "src/ui/screens/invalid_admission.lua"
            write_json(pack / "bad-admission.json", manifest)
        if any(flag in sys.argv for flag in ('--lan-radio', '--lan-locks', '--lan-bridge')):
            prefix = '310' if '--lan-radio' in sys.argv else '72, 300'
            source = (pack / "src/ui/screens/lan_access.lua").read_text()
            invalid = source.replace(f'"center", {prefix}', f'"text", {prefix}')
            (pack / "src/ui/screens/invalid_entry.lua").write_text(invalid)
            manifest = json.loads((pack / "access.json").read_text())
            manifest["views"]["replacement"]["script"] = "src/ui/screens/invalid_entry.lua"
            write_json(pack / "bad-entry-button.json", manifest)
        if '--lan-locks' in sys.argv:
            model = json.loads((base / "manifest.json").read_text())
            view = model["views"]["lan-status"]
            source = (base / view["script"]).read_text(encoding="utf-8")
            handle = "local function handle(state, action, flag, kind, card)"
            compose = "  buttons(page, prefix, kind)"
            assert source.count(handle) == source.count(compose) == 1
            source = source.replace(handle, handle + """
  if action == "fixture-locks" then
    assert(kind == "" and card == "authentication")
    host.command("enable-locks", "")
    return state
  end""")
            source = source.replace(compose, compose + """
  if kind == "authentication" then
    host.text("fixture_locks", prefix .. "authentication.enable", "center", 65, 265, 160, 25,
              "fixture-locks", "")
  end""")
            script = "src/ui/screens/extra_entry_button.lua"
            (pack / script).write_text(source, encoding="utf-8")
            manifest = json.loads((pack / "original.json").read_text())
            manifest["views"]["replacement"] = {**view, "script": script, "replaces": "hacker-elite:lan-status"}
            manifest["view_modules"] = {key: model["view_modules"][key] for key in view["imports"]}
            for module in manifest["view_modules"].values():
                target = pack / module["script"]
                target.parent.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(base / module["script"], target)
            write_json(pack / "extra-entry-button.json", manifest)
        if '--lan-bridge' in sys.argv:
            source = (pack / "src/ui/screens/lan_access.lua").read_text()
            invalid = source.replace('"hacker-elite:desktop.lan-locks."', '"missing-catalog:lan-locks."')
            (pack / "src/ui/screens/invalid_confirmation.lua").write_text(invalid)
            manifest = json.loads((pack / "access.json").read_text())
            manifest["views"]["replacement"]["script"] = "src/ui/screens/invalid_confirmation.lua"
            write_json(pack / "bad-confirmation.json", manifest)
            model = json.loads((base / "manifest.json").read_text())
            view = model["views"]["lan-preview"]
            layout = (base / view["script"]).read_text(encoding="utf-8")
            known_bridge_caption = '    host.node_caption(i, 2, slots, id)'
            assert layout.count(known_bridge_caption) == 1
            layout = layout.replace(known_bridge_caption, '    host.node_caption(i, 2, slots, label)')
            manifest = json.loads((pack / "original.json").read_text())
            manifest["view_modules"] = {key: model["view_modules"][key] for key in view["imports"]}
            for module in manifest["view_modules"].values():
                target = pack / module["script"]
                target.parent.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(base / module["script"], target)
            for name, code in (
                ("bridge-captions", layout),
                ("bad-bridge-captions", layout.replace("host.node_caption(0, 1, slots, id)",
                                                       "host.node_caption(1, 1, slots, id)")),
            ):
                script = f"src/ui/screens/{name}.lua"
                (pack / script).write_text(code, encoding="utf-8")
                manifest["views"]["replacement"] = {**view, "script": script, "replaces": "hacker-elite:lan-preview"}
                write_json(pack / f"{name}.json", manifest)
        if '--lan-radio' in sys.argv:
            factory = """
                return {lan_computer=function(company)
                    local address = "77.8.9.10"
                    host.computer(address, company .. " Radio Lab", company,
                        "hacker-elite:world.computer.lan", "hacker-elite:world.company.name",
                        10, 20, false, 1, true, 64, 5, 9, 0, true, true)
                    host.bank(address, 10)
                    host.password_challenge(address, "lab-code", 500)
                    host.challenges(address)
                    host.challenge(address, "password", 10)
                    host.challenge(address, "voice", 10)
                    host.lan(address)
                    host.lan_node(address, "router", 0, 0, 2, 1, 1, "")
                    host.lan_node(address, "terminal", 0, 190, 2, 2, 1, "scope-code")
                    host.lan_node(address, "hub", 150, 35, 2, 3, 1, "")
                    host.lan_node(address, "radio-transmitter", 300, 0, 2, 4, 1, "")
                    host.lan_node(address, "radio-receiver", 0, 350, 0, 5, 1, "")
                    host.lan_node(address, "radio-receiver", 300, 350, 0, 6, 1, "")
                    host.lan_node(address, "main-server", 150, 350, 2, 7, 1, "")
                    host.lan_node(address, "radio-receiver", 300, 230, 0, 8, 1, "")
                    host.lan_node(address, "radio-transmitter", 150, 230, 2, 9, 1, "")
                    host.lan_node(address, "radio-receiver", 150, 145, 0, 10, 1, "")
                    host.lan_radio_frequency(address, 4, 1762)
                    host.lan_radio_frequency(address, 5, 1612)
                    host.lan_radio_frequency(address, 7, 1504)
                    host.lan_radio_frequency(address, 9, 1612)
                    host.lan_valid_subnet(address, 5, 1)
                    host.lan_terminal_radio(address, 1, 5)
                    host.lan_terminal_radio(address, 1, 4)
                    host.lan_terminal_radio(address, 1, 7)
                    host.lan_link(address, 0, 2, 3, 1, 1)
                    host.lan_link(address, 2, 1, 3, 2, 1)
                    host.lan_link(address, 2, 3, 3, 3, 1)
                    host.lan_link(address, 5, 6, 0, 4, 1)
                    host.lan_link(address, 5, 8, 0, 5, 1)
                    host.lan_link(address, 2, 5, 0, 6, 1)
                    host.lan_link(address, 3, 8, 3, 7, 1)
                    host.lan_link(address, 5, 4, 0, 512, 3)
                    return address
                end}
            """
            for name, outcome in [('lan-radio-default', None), ('lan-radio-refused', -1), ('lan-radio-invalid', 0),
                                  ('lan-radio-pursuit', None), ('lan-radio-pursuit-equality', None),
                                  ('lan-radio-page-less', None), ('lan-radio-page-less-miss', None),
                                  ('lan-radio-page-less-layout', None), ('lan-radio-wake', None)]:
                layout = factory
                if name.startswith('lan-radio-pursuit'):
                    layout = layout.replace('true, 64, 5, 9,', 'true, 64, 1000, 9,').replace(
                        '    return address', '    host.lan_link(address, 2, 6, 3, 13, 1)\n    return address')
                sources = [('world.lan', 'lan-factory-v1', layout)]
                if outcome is not None:
                    sources.append(('world.lan-radio', 'lan-radio-v1',
                                    f'return {{select_receiver=function() return {outcome} end}}'))
                replacement(root, base, name, sources)
                if name in ('lan-radio-page-less', 'lan-radio-page-less-layout'):
                    folder = root / name
                    model = json.loads((base / 'manifest.json').read_text())
                    manifest = json.loads((folder / 'manifest.json').read_text())
                    manifest['requires'].append('views-v1')
                    view = model['views']['lan-status']
                    manifest['views'] = {'status': {**view, 'replaces': 'hacker-elite:lan-status'}}
                    manifest['view_modules'] = {key: model['view_modules'][key] for key in view['imports']}
                    for module in manifest['view_modules'].values():
                        destination = folder / module['script']
                        destination.parent.mkdir(parents=True, exist_ok=True)
                        shutil.copyfile(base / module['script'], destination)
                    source = (base / view['script']).read_text()
                    signature = 'local function compose(state, address, initial, count, selected, changed, company, kind, note, dial_up)'
                    assert signature in source
                    destination = folder / view['script']
                    destination.parent.mkdir(parents=True, exist_ok=True)
                    receiver = ('error("fixture receiver layout rejected")' if name.endswith('-layout') else
                                'host.text("fixture_receiver_notice", "hacker-elite:public-service.lan-router.radio.receiver.subtitle", '
                                '"subtitle", 54, 290, 410, 24, "", "")')
                    destination.write_text(source.replace(signature, f'{signature}\n  if kind == "receiver" then {receiver} end'))
                    write_json(folder / 'manifest.json', manifest)
                result = subprocess.run([str(binary), str(data), str(base), str(root), str(font), name],
                                        text=True, capture_output=True, timeout=120)
                assert result.returncode == 0, result.stderr
            sys.exit(0)
        model = json.loads((base / 'manifest.json').read_text())
        constructor = behavior_script(base, 'world.central-mainframe').read_text()
        start = constructor.index('local function central_mainframe(company)')
        mainframe = constructor[start:]
        marker = 'host.challenge(address, "password", 10)\n    host.challenge(address, "voice", 10)'
        assert mainframe.count(marker) == 1
        replacement(root, base, 'custom', [
            ('world.central-mainframe', 'central-mainframe-v1', constructor[:start] + mainframe.replace(marker,
             'host.challenge(address, "voice", 10)\n    host.challenge(address, "password", 10)')),
            ('world.voice-identification', 'voice-identification-v1',
             'return {authenticate=function(name) if name=="Speaker" then host.grant("Lua voice",2) else host.deny() end;return nil end}'),
        ])
        high = behavior_script(base, 'world.high-security').read_text()
        security = behavior_script(base, 'world.security').read_text()
        trace_request = 'elseif event == "trace-request" then begin_trace()'
        assert security.count(trace_request) == 1
        replacement(root, base, 'partial-review', [
            ('world.high-security-monitor', 'high-security-v3', '''
return {active = function()
  for i = 0, host.system_count() - 1 do
    if host.system_type(i) == 4 and host.system_enabled(i) and not host.system_bypassed(i) then
      return false
    end
  end
  error("Missing active Monitor in mainframe entry fixture")
end}
'''),
            ('world.security', 'world-security-v10', security.replace(trace_request,
             'elseif event == "trace-request" then error("Unexpected review trace request")')),
        ])
        replacement(root, base, 'review-error', [('world.high-security', 'high-security-v3', high.replace(
            'review = function(returned_kind, security, monitor_running)',
            'review = function(returned_kind, security, monitor_running) host.level(0,1);error("mainframe-private-marker")'))])
        for name, key in [('bad-entry', 'remote.mainframe.high-security.subtitle'),
                          ('bad-final', 'remote.mainframe.menu.subtitle')]:
            manifest, _ = translation_fixture(root / name, namespace='hacker-elite', locale='en',
                messages={key: message('invalid\ncaption')}, replaces=[key])
            manifest['dependencies'] = {'hacker-elite': model['version']}
            write_json(root / name / 'manifest.json', manifest)
        voice_analyser_controls(root)
        if any(flag in sys.argv for flag in ('--lan', '--lan-locks', '--lan-generated')):
            (root / 'graphics/software/dec.tif').write_bytes(tiff(20, 15, 3, bytes([20, 120, 200]) * 300))
        if '--lan-locks' in sys.argv or '--lan-bridge' in sys.argv:
            shutil.copyfile(Path(__file__).parent / "lua/scenarios/lan_locks.lua", root / "lan_locks.lua")
        if '--lan-locks' in sys.argv:
            for name, script in {
                'lan-locks-custom': 'return {apply=function() host.set(0, "enabled", false); return false end}',
                'lan-locks-error': 'return {apply=function() host.set(0, "enabled", false); error("fixture-private-lock-error") end}',
            }.items():
                replacement(root, base, name, [('world.lan-locks', 'lan-locks-v1', script)])
            for mode in ('lan-locks', 'lan-locks-restore'):
                result = subprocess.run([str(binary), str(data), str(base), str(root), str(font), mode],
                                        text=True, capture_output=True, timeout=120)
                assert result.returncode == 0, result.stderr
                assert 'fixture-lan-auth-password' not in result.stdout + result.stderr
                assert 'fixture-private-lock-error' not in result.stdout + result.stderr
            sys.exit(0)
        if '--lan-generated' in sys.argv:
            def run_generated(mode):
                result = subprocess.run([str(binary), str(data), str(base), str(root), str(font), mode],
                                        text=True, capture_output=True, timeout=120)
                assert result.returncode == 0, result.stderr
            for mode in ('lan-generated', 'lan-generated-modem', 'lan-generated-modem-restore', 'lan-generated-modem-deferred',
                         'lan-generated-radio-guarded', 'lan-generated-radio-terminals',
                         'lan-generated-level-two-cross', 'lan-generated-level-two-bridge',
                         'lan-generated-level-two-guards', 'lan-generated-level-two-remote',
                         'lan-generated-upper-chain', 'lan-generated-upper-dial-up',
                         'lan-generated-upper-frequencies', 'lan-generated-upper-serial'):
                run_generated(mode)
            (root / 'graphics/passwordscreen.tif').unlink()
            run_generated('lan-generated-modem-error')
            sys.exit(0)
        if '--lan-subnet' in sys.argv:
            shutil.copyfile(Path(__file__).parent / 'lua/scenarios/lan_hop.lua', root / 'lan_hop.lua')
            replacement(root, base, 'lan-hop-custom', [('world.lan-hop', 'lan-hop-v1', '''
                local function allow(locked, restricted, matches_subnet)
                    return locked or not restricted or matches_subnet
                end
                return {allow = allow}
            ''')])
            replacement(root, base, 'lan-hop-error', [('world.lan-hop', 'lan-hop-v1', '''
                local function allow(locked, restricted, matches_subnet)
                    if locked then error("fixture locked hop") end
                    return not restricted or matches_subnet
                end
                return {allow = allow}
            ''')])
            replacement(root, base, 'lan-generated-subnet-refused', [
                ('tasks.lan-spoof', 'lan-spoof-v1',
                 'return {required=function() return 113 end, succeeds=function() return false end}'),
            ])
            shutil.copyfile(Path(__file__).parent / 'lua/scenarios/lan_spoof_work.lua', root / 'lan_spoof_work.lua')
            for name, final_work in (('lan-spoof-work-redial', 35), ('lan-spoof-work-error', 70)):
                replacement(root, base, name, [('tasks.lan-spoof-flow', 'lan-spoof-flow-v1', f'''
                    return {{ choose = function(required, completed, units, version, difficulty)
                        assert(required == 70 and version == 1 and difficulty == 1)
                        if completed < 30 then
                            host.set_completed(completed + units // 2)
                            return "continue"
                        end
                        host.set_completed({final_work})
                        return host.succeeds() and "succeeded" or "failed"
                    end }}
                ''')])
            replacement(root, base, 'lan-probe-redial-legacy', [('tasks.lan-probe', 'lan-probe-v1', """
                return {
                    required=function(stage) return stage == "system" and 70 or 100 end,
                    advance=function(_, required, completed, units)
                        return math.min(completed + units, required)
                    end
                }
            """)])
            replacement(root, base, 'lan-probe-redial-custom', [('tasks.lan-probe', 'lan-probe-v2', """
                local function advance(stage, required, completed, units, _, target)
                    local work = math.min(completed + units, required)
                    if stage == "system" then
                        if work == required then host.reveal(target, 2) end
                    elseif host.target_accessible() and work == required then
                        for index = 0, host.link_count() - 1 do
                            local from = host.link_value(index, "from")
                            local to = host.link_value(index, "to")
                            if from == target and host.link_value(index, "visibility") == 0 then
                                host.reveal_link(index, 3)
                                if host.node_value(to, "visibility") == 0 then host.reveal(to, 1) end
                            end
                        end
                    end
                    return work
                end
                return {required=function(stage) return stage == "system" and 70 or 80 end, advance=advance}
            """)])
            for mode in lan_cases:
                result = subprocess.run([str(binary), str(data), str(base), str(root), str(font), mode],
                                        text=True, capture_output=True, timeout=120)
                assert result.returncode == 0, result.stderr
            sys.exit(0)
        if '--lan-bridge' in sys.argv:
            for name, script in {
                'lan-bridge-custom': 'return {isolate=function() host.set(1, "enabled", false); return false end}',
                'lan-bridge-error': 'return {isolate=function() host.set(0, "enabled", true); error("fixture-bridge-private") end}',
            }.items():
                replacement(root, base, name, [('world.lan-isolation', 'lan-isolation-v1', script)])
            for mode in ('lan-bridge', 'lan-bridge-restore'):
                result = subprocess.run([str(binary), str(data), str(base), str(root), str(font), mode],
                                        text=True, capture_output=True, timeout=120)
                assert result.returncode == 0, result.stderr
                assert 'fixture-bridge-private' not in result.stdout + result.stderr
                profiles = root / 'lan-bridge-default-profiles'
                files = {path.name: (path.read_bytes(), path.stat().st_mtime_ns)
                         for path in profiles.iterdir() if path.is_file()}
                if mode == 'lan-bridge':
                    assert any(name.startswith('Agent.state') for name in files)
                    saved = files
                else:
                    assert files == saved
            sys.exit(0)
        if '--lan-terminal' in sys.argv:
            def run(mode):
                result = subprocess.run([str(binary), str(data), str(base), str(root), str(font), mode],
                                        text=True, capture_output=True, timeout=120)
                assert result.returncode == 0, result.stderr
                assert 'fixture-terminal-password' not in result.stdout + result.stderr
            run('lan-terminal')
            profiles = root / 'lan-terminal-profiles'
            saved = {path: path.read_bytes() for path in profiles.iterdir() if path.is_file()}
            wire = max((json.loads(path.read_bytes()[8:-4]) for path in profiles.glob('Agent.state[01]')),
                       key=lambda record: record['state']['generation'])
            assert any(node['kind'] == 'terminal'
                       for computer in wire['state']['company_world']['computers']
                       for node in (computer.get('lan_topology') or {}).get('nodes', []))
            run('lan-terminal-restore')
            assert {path: path.read_bytes() for path in profiles.iterdir() if path.is_file()} == saved
            sys.exit(0)
        if '--lan-modem' in sys.argv:
            replacement(root, base, 'lan-modem-default', [
                ('world.lan-pursuit', 'lan-pursuit-v1',
                 'return {advance=function() return "none" end, investigation_date=function() error("No catch") end}'),
            ])
            modem = root / 'lan-modem-default'
            manifest = json.loads((modem / 'manifest.json').read_text())
            manifest['views'] = {
                'preflight': {'script': 'preflight.lua', 'replaces': 'hacker-elite:lan-status-preflight'},
            }
            manifest['requires'].append('views-v1')
            write_json(modem / 'manifest.json', manifest)
            (modem / 'preflight.lua').write_text("""
return {handle = function(kind, required)
  if kind == "modem" then
    assert(required == "pending")
    return ""
  end
  return required ~= "" and "open" or ""
end}
""", encoding='utf-8')
            def run(modem_mode):
                result = subprocess.run([str(binary), str(data), str(base), str(root), str(font), modem_mode],
                                        text=True, capture_output=True, timeout=120)
                assert result.returncode == 0, result.stderr
                assert 'fixture-modem-password' not in result.stdout + result.stderr
            run('lan-modem')
            sources = {
                'pending': 'return "pending"',
                'invalid': 'return "status"',
                'error': 'error("fixture arrival failed")',
            }
            for case, decision in sources.items():
                replacement(root, base, f'lan-modem-arrival-{case}', [
                    ('world.lan-arrival', 'lan-arrival-v1', f"""
                        local function select(current, destination, challenge)
                            assert(current == "router" and destination == "modem" and challenge)
                            {decision}
                        end
                        return {{select = select}}
                    """),
                ])
            base_version = json.loads((base / 'manifest.json').read_text())['version']
            ui = base / 'src/ui'
            pack = view_pack(root, base_version, 'lan-modem-arrival-layout', 'remote-password',
                             modules={'remote': ui / 'remote.lua'})
            password = (ui / 'screens/remote_password.lua').read_text()
            signature = 'local function compose(state, address, initial, count, selected, changed, site, name)'
            assert signature in password
            (pack / 'layout.lua').write_text(password.replace(
                signature, signature + '\n  if site == "lan-modem" then error("fixture modem layout rejected") end'))
            for case in ('prompt', 'layout', *sources):
                run(f'lan-modem-arrival-{case}')
            profiles = root / 'lan-modem-default-profiles'
            saved = {path: (path.read_bytes(), path.stat().st_mtime_ns) for path in profiles.iterdir() if path.is_file()}
            wire = max((json.loads(path.read_bytes()[8:-4]) for path in profiles.glob('Agent.state[01]')),
                       key=lambda record: record['state']['generation'])
            alias = next(host for host in wire['state']['hosts'] if host['address'] == '01234-567890')
            assert alias['lan_dial_up']['node'] == 24 and alias['files'] is None
            run('lan-modem-restore')
            assert {path: (path.read_bytes(), path.stat().st_mtime_ns) for path in saved} == saved
            sys.exit(0)
        if '--lan-pursuit' in sys.argv:
            with (root / 'graphics/theme.txt').open('a') as theme:
                theme.write('ButtonNormalA 0.15 0.2 0.25\nButtonNormalB 0.15 0.2 0.25\n'
                            'ButtonHighlightedA 0.5 0.6 0.7\nButtonHighlightedB 0.5 0.6 0.7\n'
                            'ButtonClickedA 0.3 0.55 0.25\nButtonClickedB 0.3 0.55 0.25\n')
            lan_preview_fixture(root)
            shutil.copyfile(Path(__file__).parent / "lua/scenarios/lan_pursuit.lua", root / "lan_pursuit.lua")
            script = behavior_script(base, 'world.lan-pursuit').read_text()
            security = behavior_script(base, 'world.security').read_text().replace(
                '    local count, size, caught',
                '    assert(event ~= "monitor-update" and event ~= "trace-update")\n'
                '    local count, size, caught')
            catch = behavior_script(base, 'world.lan-catch').read_text()
            replacement(root, base, 'lan-pursuit-custom', [
                ('world.lan-pursuit', 'lan-pursuit-v1', script.replace(
                    'host.wait_for(truncate(number(host.ext_store_float(normal(10, 5)))) * 1000)', 'host.wait_for(250)').replace(
                    'return date + truncate(normal(30, 10))', 'return date + 45')),
                ('world.security', 'world-security-v10', security),
                ('world.lan-catch', 'behaviors-v1', catch.replace('"npc-attempt"', '"org.example.flow:lan-investigation"')),
            ])
            custom = root / 'lan-pursuit-custom'
            manifest_path = custom / 'manifest.json'
            manifest = json.loads(manifest_path.read_text())
            model = json.loads((base / 'manifest.json').read_text())
            attempt = dict(model['behaviors']['events.npc-attempt'], script='scripts/lan-investigation.lua')
            attempt.pop('imports', None)
            manifest['behaviors']['events.lan-investigation'] = attempt
            write_json(manifest_path, manifest)
            (custom / attempt['script']).write_text('''return {
  accepts = function(name) return name ~= "" end,
  dispatch = function() host.apply(); return nil end,
}''', encoding='utf-8')
            replacement(root, base, 'lan-pursuit-error', [
                ('world.lan-pursuit', 'lan-pursuit-v1', script.replace(
                    'return date + truncate(normal(30, 10))', 'error("fixture investigation refused")')),
            ])
            sequence = behavior_script(base, 'world.connected-pursuit').read_text()
            replacement(root, base, 'lan-pursuit-sequence-error', [
                ('world.connected-pursuit', 'world-security-v11',
                 sequence.replace('if outcome == "caught" then return nil end',
                                  'if outcome == "caught" then host.update_player() end')),
            ])
            replacement(root, base, 'lan-pursuit-consequence-error', [
                ('world.lan-catch', 'lan-pursuit-v1', catch.replace('  host.disconnect()\n', '')),
            ])
            replacement(root, base, 'lan-pursuit-attempt-error', [
                ('world.lan-catch', 'lan-pursuit-v1', catch.replace('"npc-attempt"', '"npc-dispatch"')),
            ])
            alert = behavior_script(base, 'world.lan-alert').read_text()
            replacement(root, base, 'lan-pursuit-quiet', [
                ('world.lan-alert', 'lan-pursuit-v1', alert.replace('local alarm = awake and not highlighted', 'local alarm = false')),
                ('world.lan-catch', 'behaviors-v1', catch.replace('host.queue_npc_attempt("npc-attempt")',
                                                                'host.schedule_attempt()')),
            ])
            replacement(root, base, 'lan-pursuit-insensitive', [
                ('world.lan-alert', 'lan-pursuit-v1', alert.replace('  ["main-server"] = true,\n', '')),
            ])
            for mode in ('lan-pursuit', 'lan-pursuit-restore'):
                result = subprocess.run([str(binary), str(data), str(base), str(root), str(font), mode],
                                        text=True, capture_output=True, timeout=90)
                assert result.returncode == 0, result.stderr
                print(result.stdout, end='')
                if mode == 'lan-pursuit':
                    saved = {path: (path.read_bytes(), path.stat().st_mtime_ns)
                             for name in ('default', 'custom', 'monitor', 'queued', 'quiet')
                             for path in (root / f'lan-pursuit-{name}-profiles').iterdir() if path.is_file()}
            assert saved and {path: (path.read_bytes(), path.stat().st_mtime_ns) for path in saved} == saved
            sys.exit(0)
        if '--lan' in sys.argv:
            (root / 'graphics/software/log.tif').write_bytes(tiff(20, 15, 3, bytes([80, 160, 30]) * 20 * 15))
            # Exercise the authentication gates independently of the real-time pursuit.
            quiet = ('world.lan-pursuit', 'lan-pursuit-v1',
                     'return {advance=function() return "none" end, investigation_date=function() error("No catch") end}')
            replacement(root, base, 'lan-default', [quiet])
            replacement(root, base, 'lan-console-retained', [quiet])
            replacement(root, base, 'lan-custom', [
                quiet,
                ('world.voice-identification', 'voice-identification-v1',
                 'return {authenticate=function(name) if name=="Speaker" then host.grant("Lua voice",2) else host.deny() end;return nil end}'),
            ])
            def run(mode):
                result = subprocess.run([str(binary), str(data), str(base), str(root), str(font), mode],
                                        text=True, capture_output=True, timeout=180)
                assert result.returncode == 0, result.stderr
                assert 'lan-fixture-password' not in result.stdout + result.stderr
                print(result.stdout, end='')
            run('lan-console-retained')
            run('lan')
            saved = {}
            for name in ('lan-default', 'lan-custom'):
                profiles = root / (name + '-profiles')
                wire = max((json.loads(path.read_bytes()[8:-4]) for path in profiles.glob('Agent.state[01]')),
                           key=lambda record: record['state']['generation'])
                server = next(computer for computer in wire['state']['company_world']['computers']
                              if computer.get('layout') == 'lan-router')
                assert server['lan_topology']['nodes'][-1]['kind'] == 'main-server'
                assert server['password_challenge']['difficulty'] == 500 and server['running']
                saved.update({path: (path.read_bytes(), path.stat().st_mtime_ns)
                              for path in profiles.iterdir() if path.is_file()})
            run('lan-restore')
            assert {path: (path.read_bytes(), path.stat().st_mtime_ns) for path in saved} == saved
            run('lan-infiltration')
            run('lan-darwin')
            if '--capture' in sys.argv:
                captures = Path(sys.argv[sys.argv.index('--capture') + 1]).resolve()
                captures.mkdir(parents=True, exist_ok=True)
                for source in root.glob('lan-main-server-*.bmp'):
                    shutil.copy2(source, captures / source.name)
            sys.exit(0)

        (root / 'data').mkdir(exist_ok=True)
        (root / 'data/wordlist.txt').write_text('wren lark crane finch')
        challenge_child_routes(root, base, "mainframe", "userid")
        for mode in ['reset', 'prepare', 'restore']:
            result = subprocess.run([str(binary), str(data), str(base), str(root), str(font), mode],
                text=True, capture_output=True, timeout=180)
            assert 'mainframe-private-marker' not in result.stdout + result.stderr
            assert result.returncode == 0, result.stderr
            assert not result.stderr, result.stderr
            print(result.stdout, end='')
