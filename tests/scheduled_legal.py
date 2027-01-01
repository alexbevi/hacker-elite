# SPDX-License-Identifier: GPL-3.0-or-later
"""Due legal events publish complete world candidates through checked ownership."""
from pathlib import Path
import copy
import json
import shutil
import subprocess
import sys
import tempfile
from person_legal import packs
from session_startup import fixtures
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack

if __name__ == '__main__':
    binary, data, base = [Path(p).resolve() for p in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix='he scheduled legal ') as directory:
        root = Path(directory)
        fixtures(root, base)
        test_root = Path(__file__).resolve().parent
        scenario = test_root / "lua/scenarios/scheduled_legal.lua"
        shutil.copyfile(scenario, root / scenario.name)
        packs(root, base)
        model = json.loads((base / 'manifest.json').read_text())
        for name, factory in (("admin-factory", "factory"), ("missing-admin-factory", "missing")):
            folder = shutil.copytree(root / "factory", root / name)
            manifest = json.loads((folder / "manifest.json").read_text())
            manifest["requires"].extend(["company-admin-replacement-v1", "administrator-person-factory-v1"])
            target = "world.company-admin-replacement"
            manifest["behaviors"]["administrators"] = dict(model["behaviors"][target], script="scripts/admin.lua")
            manifest["replacements"] = {f"hacker-elite:{target}": "administrators"}
            (folder / "scripts/admin.lua").write_text(f"""
local function replace(name, status)
    if status == 0 then return nil end
    for index = 0, host.company_count() - 1 do
        if host.administrator_name(index) == name then
            local person = host.create_person_with("org.example.factory:{factory}")
            host.set_administrator(index, host.person_name(person))
        end
    end
    return nil
end

return {{replace = replace, repair = function() return nil end}}
""", encoding="utf-8")
            write_json(folder / "manifest.json", manifest)
        folder = root / 'player-subject'
        manifest = gameplay_pack(folder)
        manifest['dependencies'] = {'hacker-elite': model['version']}
        subject = 'world.person-legal-subject'
        manifest['behaviors'] = {'subject': dict(model['behaviors'][subject], script='scripts/flow.lua')}
        manifest['replacements'] = {f'hacker-elite:{subject}': 'subject'}
        shutil.copyfile(test_root / 'fixtures/person-legal-subject.lua', folder / 'scripts/flow.lua')
        write_json(folder / 'manifest.json', manifest)
        folder = root / 'late-description'
        manifest = gameplay_pack(folder)
        manifest['dependencies'] = {'hacker-elite': model['version']}
        manifest['requires'].append('world-security-v10')
        declaration = copy.deepcopy(model['behaviors']['world.security'])
        declaration['script'] = 'scripts/flow.lua'
        manifest['behaviors'] = {'security': declaration}
        manifest['replacements'] = {'hacker-elite:world.security': 'security'}
        write_json(folder / 'manifest.json', manifest)
        source = behavior_script(base, 'world.security').read_text().replace(
            'local function describe(address, bank)',
            'local function describe(address, bank)\n'
            '    if host.has_computer() and host.computer_type()==16 then error("legal-private-marker") end', 1)
        (folder / 'scripts/flow.lua').write_text(source)
        target = 'events.arrest-warning'
        for name, effect in [
            ('legacy-event', 'assert(host.reschedule == nil); host.apply()'),
            ('changed-subject', 'host.warn_person_legal(host.legal_subject() .. " different")'),
            ('wrong-warning-phase', 'host.resolve_person_legal(host.legal_subject())'),
        ]:
            folder = root / name
            manifest = gameplay_pack(folder)
            manifest['dependencies'] = {'hacker-elite': model['version']}
            declaration = copy.deepcopy(model['behaviors'][target])
            declaration.pop('one_shot', None)
            declaration.pop('event_effect', None)
            declaration['script'] = 'scripts/event.lua'
            manifest['behaviors'] = {'warning': declaration}
            if name == 'legacy-event':
                manifest['behaviors']['events.copied-legal'] = dict(
                    declaration, event_effect='person-legal', one_shot=True)
            manifest['replacements'] = {'hacker-elite:' + target: 'warning'}
            (folder / declaration['script']).write_text(
                'return {accepts=function(payload) return payload == "v1" end, '
                f'dispatch=function() {effect}; return nil end}}')
            write_json(folder / 'manifest.json', manifest)
        for name, rule in [('selected-rule', 'org.example.legal:legal'), ('missing-rule', 'org.example.legal:missing')]:
            folder = shutil.copytree(root / 'custom', root / name)
            manifest = json.loads((folder / 'manifest.json').read_text())
            manifest['requires'].append('pack-person-legal-rule-v1')
            target = 'events.arrest'
            declaration = copy.deepcopy(model['behaviors'][target])
            declaration['script'] = 'scripts/event.lua'
            declaration.pop('event_effect', None)
            manifest['behaviors']['arrest'] = declaration
            manifest['replacements'] = {'hacker-elite:' + target: 'arrest'}
            (folder / declaration['script']).write_text(
                'return {accepts=function(payload) return payload == "v1" end, '
                f'dispatch=function() host.select_person_legal("{rule}"); return nil end}}')
            write_json(folder / 'manifest.json', manifest)
        for name in ('compat-apply', 'compat-named', 'compat-warning-error'):
            folder = shutil.copytree(root / 'custom', root / name)
            manifest = json.loads((folder / 'manifest.json').read_text())
            manifest['requires'].append('person-legal-rule-selector-v1')
            selector = 'world.person-legal-compatibility'
            manifest['behaviors']['selector'] = dict(model['behaviors'][selector], script='scripts/select.lua')
            manifest['replacements'] = {f'hacker-elite:{selector}': 'selector'}
            (folder / 'scripts/select.lua').write_text("""
return {select=function(kind)
    assert(kind == "arrest" or kind == "arrest-warning" or kind == "shot-by-feds-warning")
    host.bind("org.example.legal:legal")
    return nil
end}
""")
            for kind in ('arrest', 'arrest-warning', 'shot-by-feds-warning'):
                event = 'events.' + kind
                declaration = dict(model['behaviors'][event], script=f'scripts/{kind}.lua')
                declaration.pop('event_effect', None)
                manifest['behaviors'][kind] = declaration
                manifest['replacements'][f'hacker-elite:{event}'] = kind
                effect = 'host.apply()'
                if name != 'compat-apply':
                    operation = 'warn_person_legal' if kind.endswith('warning') else 'resolve_person_legal'
                    effect = f'host.{operation}(host.legal_subject())'
                (folder / declaration['script']).write_text(
                    'return {accepts=function(payload) return payload == "v1" end, '
                    f'dispatch=function() {effect}; return nil end}}')
            if name == 'compat-warning-error':
                path = folder / manifest['behaviors']['legal']['script']
                script = path.read_text().replace(
                    'resolve=function(kind) once();',
                    'resolve=function(kind) once(); if kind == "arrest-warning" then error("legal-private-marker") end;')
                path.write_text(script)
            write_json(folder / 'manifest.json', manifest)
        for suffix in [[], ['restart']]:
            result = subprocess.run([str(binary), str(root), str(data), str(base), *suffix],
                                    capture_output=True, text=True, cwd=root, timeout=210)
            assert all(secret not in result.stdout + result.stderr
                       for secret in ['scheduled-legal-private-key', 'legal-private-marker'])
            print(result.stdout, end='')
            if result.returncode:
                raise RuntimeError(result.stderr)
