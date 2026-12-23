# SPDX-License-Identifier: GPL-3.0-or-later
"""Complete generated paid jobs through Desktop and verify a fresh process."""
import copy
from contextlib import nullcontext
import shutil
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

from desktop import fixtures
from gameplay_pack_fixture import behavior_script
from tiff_probe import tiff
from catalog_selection_fixture import translation_fixture
from catalog_fixture import write_json, replace_text


SOCIAL_DETAILS = {'format': 'icu-mf1', 'text':
    'Set Personal Status to {status} for {person}.\n{location}\n{address}\nReply to {contact}.',
    'arguments': {key: 'string' for key in ['status', 'person', 'location', 'address', 'contact']}}

CRIMINAL_DETAILS = {'format': 'icu-mf1', 'text':
    'Add conviction {conviction} for {person}.\n{location}\n{address}\nReply to {contact}.',
    'arguments': {key: 'string' for key in ['conviction', 'person', 'location', 'address', 'contact']}}


def criminal_live_rule(source, namespace, conviction):
    source = source.replace('        local kind = mission_type(rank)',
        '        local kind = mission_type(rank); if not initial and rank >= 5 then kind = 4 end')
    source = source.replace('            local family = scaled_draw(3)',
        '            local family = scaled_draw(3); if not initial then family = 2 end')
    start = source.index('local function criminal(')
    end = source.index('\nlocal function ', start+1)
    rule = source[start:end]
    rule = rule.replace('    local acceptance = math.min(10, difficulty + scaled_draw(2))',
                        '    local acceptance = 2; scaled_draw(2)')
    rule = rule.replace('    local subtype = scaled_draw(3)',
        '    local subtype = scaled_draw(3); if not initial then subtype = 0 end')
    line = '    local conviction = ({"Robbery", "High tech fraud", "None"})[subtype + 1]'
    assert line in rule
    rule = rule.replace(line, line+f'\n    if not initial then conviction = "{conviction}" end')
    rule = rule.replace('prefix .. "public", prefix .. "details." .. variant)',
        f'prefix .. "public", initial and prefix .. "details." .. variant or "{namespace}:missions.criminal.details")')
    rule = rule.replace('    host.offer_text(id, "details", "person", person)',
        '    host.offer_text(id, "details", "person", person)\n'
        '    if not initial then host.offer_text(id, "details", "conviction", conviction) end')
    assert '"conviction", conviction' in rule
    return source[:start]+rule+source[end:]


def social_live_rule(source, namespace, status):
    source = source.replace('        local kind = mission_type(rank)',
        '        local kind = mission_type(rank); if not initial and rank >= 4 then kind = 4 end')
    source = source.replace('            local family = scaled_draw(3)',
        '            local family = scaled_draw(3); if not initial then family = 1 end')
    start = source.index('local function social_security(')
    end = source.index('\nlocal function ', start+1)
    rule = source[start:end]
    rule = rule.replace('    local status = subtype == 0 and "Deceased" or "Employed"',
        '    local status = subtype == 0 and "Deceased" or "Employed"\n'
        f'    if not initial then status = "{status}" end')
    rule = rule.replace('prefix .. "details." .. variant)',
        f'initial and prefix .. "details." .. variant or "{namespace}:missions.social.details")')
    rule = rule.replace('    host.offer_text(id, "details", "person", person)',
        '    host.offer_text(id, "details", "person", person)\n'
        '    if not initial then host.offer_text(id, "details", "status", status) end')
    assert status in rule and '"status", status' in rule
    return source[:start] + rule + source[end:]


def financial_live_rule(source):
    line = '        local kind = mission_type(rank)'
    assert line in source
    return source.replace(line, line+'; if not initial and rank >= 5 then kind = 3 end')


def financial_query(base, marker):
    source = behavior_script(base, 'missions.financial-query').read_text()
    line = '        if host.contains(body, tostring(value)) then return "completed" end'
    assert line in source
    source = source.replace(line,
        f'        if host.contains(body, "{marker}") and host.contains(body, tostring(value)) then return "completed" end')
    return source.replace('return host.ascii_contains(body, receiver) and "completed" or "not-responsible"',
        f'return host.contains(body, "{marker}") and host.ascii_contains(body, receiver) and "completed" or "not-responsible"')


def prepare_financial(root, base):
    from gameplay_pack_fixture import gameplay_pack
    model = json.loads((base/'manifest.json').read_text())
    folder = root/'custom'
    custom = json.loads((folder/'manifest.json').read_text())
    (folder/'scripts/generation.lua').write_text(financial_live_rule((folder/'scripts/generation.lua').read_text()))
    query = copy.deepcopy(model['behaviors']['missions.financial-query'])
    query['script'] = 'scripts/financial-query.lua'
    custom['behaviors']['missions.financial-query'] = query
    custom['replacements']['org.hackerelite.base:missions.financial-query'] = 'missions.financial-query'
    custom['requires'].append('financial-mission-v2')
    (folder/query['script']).write_text(financial_query(base, 'verified é'))
    write_json(folder/'manifest.json', custom)

    retained = root/'retained-custom'
    shutil.copytree(folder, retained)
    kept = copy.deepcopy(custom)
    for target in ['missions.generate', 'missions.financial-query', 'world.mail']:
        del kept['behaviors'][target]
        del kept['replacements']['org.hackerelite.base:'+target]
    write_json(retained/'manifest.json', kept)

    folder = root/'changed-financial'
    changed = gameplay_pack(folder)
    changed['id'] = 'org.example.changed-financial'
    generation_feature, = (feature for feature in model['requires'] if feature.startswith('mission-generation-v'))
    changed['requires'] += [generation_feature, 'financial-mission-v2', 'financial-world-v2', 'financial-record-v1', 'world-mail-v8', 'messageformat-v1']
    changed['dependencies'] = {'org.hackerelite.base':model['version']}
    changed['behaviors'] = {}
    for target, filename in [('missions.generate','generation.lua'), ('missions.financial-query','query.lua'),
                             ('world.mail','mail.lua'), ('world.financial','financial.lua'), ('records.financial','financial.lua')]:
        declaration = copy.deepcopy(model['behaviors'][target])
        declaration['script'] = 'scripts/'+filename
        changed['behaviors'][target] = declaration
        changed['replacements']['org.hackerelite.base:'+target] = target
        source = (base/model['behaviors'][target]['script']).read_text()
        if target == 'missions.generate':
            source = financial_live_rule(source).replace('initial and date or date + 720 * 60', 'initial and date or date + 900')
            source = source.replace('    payment = payment < 0 and -((-payment) // 100) * 100 or (payment // 100) * 100', '    payment = 888')
        elif target == 'missions.financial-query':
            source = financial_query(base, 'reviewed é')
        elif target == 'world.mail':
            source = source.replace('  local amount, body = payment, "completed.full"',
                '  local amount, body = payment, "completed.full"\n  if host.mission(index,"type")==3 then amount=amount+29 end')
            source = source.replace('  local difficulty = host.mission(index, "difficulty")',
                '  local difficulty = host.mission(index, "difficulty")\n  if host.mission(index,"type")==3 then difficulty=difficulty+1 end')
        else:
            source = 'error("Known saved financial world must not run initialization")'
        (folder/declaration['script']).write_text(source)
    write_json(folder/'manifest.json', changed)
    shutil.copytree(folder, root/'changed-financial-custom')
    changed['dependencies'][custom['id']] = custom['version']
    write_json(root/'changed-financial-custom/manifest.json', changed)

    messages = json.loads((base/'locales/en.json').read_text())['messages']
    keys = ['missions.financial.description.'+mode for mode in ['balance','loan','trace']]
    catalog, _ = translation_fixture(root/'financial-catalog-after-save',
        identity='org.example.saved-financial-catalog', namespace='org.hackerelite.base', locale='en',
        messages={key:replace_text(messages[key], 'Saved catalog : '+messages[key]) for key in keys}, replaces=keys)
    catalog['dependencies']['org.hackerelite.base'] = model['version']
    write_json(root/'financial-catalog-after-save/manifest.json', catalog)


def beginner_acceptance(source):
    source = source.replace('    local acceptance = math.min(10, difficulty + host.random(0, 1))',
                            '    local acceptance = 2; host.random(0, 1)')
    native = '    local acceptance = math.min(10, difficulty + scaled_draw(2))\n    local size_value'
    assert source.count(native) == 1
    return source.replace(native, '    local acceptance = 2; scaled_draw(2)\n    local size_value')


def prepare(root, base, academic=False, reset_schedule=False, initialized=False, social=False, criminal=False, financial=False):
    fixtures(root, base)
    (root / 'graphics/software/del.tif').write_bytes(tiff(20, 15, 3, bytes([80, 160, 30]) * 20 * 15))
    (root / 'graphics/software/dec.tif').write_bytes(tiff(20, 15, 3, bytes([80, 160, 30]) * 20 * 15))
    if initialized or social or criminal or financial:
        (root / 'graphics/software/go.tif').write_bytes(tiff(20, 15, 3, bytes([80, 160, 30]) * 20 * 15))
    for name, width, height in [('userid', 220, 120), ('proceed', 80, 15), ('proceed_h', 80, 15), ('proceed_c', 80, 15)]:
        (root / f'graphics/{name}.tif').write_bytes(tiff(width, height, 3, bytes([30, 60, 90]) * width * height))
    folder = root / 'custom'
    (folder / 'scripts').mkdir(parents=True)
    manifest = json.loads((base / 'manifest.json').read_text())
    generation_feature, = (feature for feature in manifest['requires'] if feature.startswith('mission-generation-v'))
    behaviors = {}
    targets = [('missions.generate', 'generation.lua'), ('world.mail', 'mail.lua'),
               ('tasks.file-deleter', 'deleter.lua'), ('tasks.decrypter', 'decrypter.lua')]
    if reset_schedule:
        targets = [('world.security-reset', 'reset.lua')]
        (root / 'data/wordlist.txt').write_text(''.join(f'pw{i:06}\n' for i in range(256)))
    if initialized:
        targets = [('world.initialized-computers', 'initialized.lua'), ('world.security-reset', 'reset.lua')]
        (root / 'data/custom-initialized.txt').write_text('delta\n')
    if academic or social:
        targets.append(('world.population', 'population.lua'))
    if academic or social or criminal:
        (root / 'graphics/photos').mkdir()
        for index in range(21):
            (root / f'graphics/photos/image{index}.tif').write_bytes(tiff(128, 160, 3, bytes([40+index*8,50,100])*128*160))
    if criminal:
        targets.append(('world.criminal', 'criminal.lua'))
        from criminal_entry import entry_assets
        entry_assets(root)
    for target, file in targets:
        declaration = copy.deepcopy(manifest['behaviors'][target])
        original = (base / declaration['script']).read_text()
        declaration['script'] = 'scripts/' + file
        if target == 'world.initialized-computers':
            original = original.replace('"data/wordlist.txt"', '"data/custom-initialized.txt"').replace(
                '"Uplink Internal Services System"', '"Lua Internal"').replace('"rosebud"', '"Lua-test"').replace(
                '"Uplink"', '"Lua Uplink"')
        elif target == 'world.security-reset' and initialized:
            original = '''return {
change_codes=function(i)return nil end,check=function(i)return nil end,
sweep=function()
 for i=0,host.computer_count()-1 do
  local role=host.computer_role(i)
  if role=="uplink-internal" then host.enable_all(i) end
  if role=="uplink-test" then host.password(i,host.account_index(i,"admin"),"Lua "..host.random(1000,9999)) end
 end
 return nil
end,
disconnect=function(cursor)return nil end,
next_deadline=function(date,initial)return date+(initial and 3600 or 14400)end}'''
        elif target == 'world.security-reset':
            original = '''return {
change_codes=function(i)return nil end,check=function(i)return nil end,
sweep=function()
 for i=0,host.computer_count()-1 do
  if host.computer_type(i)==2 then
   for s=0,host.system_count(i)-1 do
    if host.system_type(i,s)==1 then
     host.password(i,host.account_index(i,"admin"),"Lua "..host.random(1000,9999));host.enable_all(i);return nil
    end
   end
  end
 end
 return nil
end,
disconnect=function(c)return nil end,
next_deadline=function(d,i)return d+(i and 3600 or 14400)end}'''
        elif target == 'missions.generate':
            # This fixture covers named-file and record journeys. ALL has separate acceptance.
            original = original.replace('elseif family == 1 and kind == 1 then',
                                        'elseif family == 1 and kind == 1 and false then')
            original = original.replace('initial and date or date + 720 * 60', 'initial and date or date + 1800')
            original = beginner_acceptance(original)
            rounding = '    payment = payment < 0 and -((-payment) // 100) * 100 or (payment // 100) * 100'
            assert rounding in original
            original = original.replace(rounding, '    payment = 777')
            original = original.replace('    local title = string.sub(host.computer_text(target, "name"), 1, 3) .. "-data-" .. scaled_draw(99999)',
                                        '    size = 4\n    local title = "Lua-owned-brief-" .. scaled_draw(99999)')
            assert 'payment = 777' in original and 'size = 4' in original
            if academic:
                original = original.replace('        local kind = mission_type(rank)',
                    '        local kind = mission_type(rank); if not initial and rank >= 3 then kind = 4 end')
                original = original.replace('            local family = scaled_draw(3)',
                    '            local family = scaled_draw(3); if not initial then family = 0 end')
                original = original.replace(
                    '    local acceptance = math.min(10, difficulty + scaled_draw(2))\n'
                    '    payment = 777\n    local subtype = scaled_draw(4)',
                    '    local acceptance = 2; scaled_draw(2)\n'
                    '    payment = 777\n    local subtype = scaled_draw(4); if not initial then subtype = 3 end')
                original = original.replace('        qualification = qualifications[scaled_draw(#qualifications) + 1]',
                    '        qualification = qualifications[scaled_draw(#qualifications) + 1]\n'
                    '        if not initial then qualification = "Lua qualification é" end')
            if social:
                original = social_live_rule(original, 'org.example.paid-missions', 'Lua status é')
            if criminal:
                original = criminal_live_rule(original, 'org.example.paid-missions', 'Lua conviction é')
        elif target == 'world.mail':
            original = original.replace('  local amount, body = payment, "completed.full"',
                                        '  local amount, body = payment, "completed.full"\n'
                                        '  if host.contact(index) ~= internal then amount = amount + 17 end')
            original = original.replace('  local difficulty = host.mission(index, "difficulty")',
                                        '  local difficulty = host.mission(index, "difficulty")\n'
                                        '  if host.contact(index) ~= internal then difficulty = difficulty + 4 end')
            assert original.count('kind == 2 and 5 or') == 1
            original = original.replace('kind == 2 and 5 or', 'kind == 2 and 37 or')
            if academic or social or criminal:
                assert original.count('kind == 4 and -5 or') == 1
                original = original.replace('kind == 4 and -5 or', 'kind == 4 and 37 or')
            assert 'amount = amount + 17' in original and 'difficulty = difficulty + 4' in original
        elif target == 'world.criminal':
            original = original.replace('"785.234.87.124"', '"77.8.9.12"').replace(
                '"Global Criminal Database"', '"Lua Criminal Store"')
        elif target == 'world.population':
            original = original.replace('"443.65.765.2"', '"77.8.9.10"').replace(
                '"International Academic Database"', '"Lua Academic Store"')
            if social:
                original = original.replace('"653.76.235.432"', '"77.8.9.11"').replace(
                    '"International Social Security Database"', '"Lua Social Store"')
        elif target == 'tasks.file-deleter':
            original = original.replace('size * 9', 'size * 3')
            assert 'size * 3' in original
        else:
            original = original.replace('size * 90', 'size * 3').replace('version >= encrypted', 'version + 2 >= encrypted')
            assert 'size * 3' in original and 'version + 2 >= encrypted' in original
        behaviors[target] = declaration
        (folder / declaration['script']).write_text(original)
    custom = {'format_version': 1, 'id': 'org.example.paid-missions', 'version': '1.0.0',
              'title': 'Changed generated jobs and company rewards', 'requires': ['catalogs-v1', 'messageformat-v1',
              'behaviors-v1', generation_feature, 'world-mail-v8', 'file-deleter-v1', 'decrypter-v1'], 'default_locale': None, 'catalogs': {},
              'dependencies': {'org.hackerelite.base': manifest['version']}, 'script_api': 1, 'lua': '5.5',
              'behaviors': behaviors, 'replacements': {f'org.hackerelite.base:{key}': key for key in behaviors},
              'provenance': {'author': 'Hacker Elite contributors', 'license': 'GPL-3.0-or-later',
                             'source': 'Synthetic mission generation/reward replacement for UI acceptance.'}}
    if academic or social or criminal:
        custom['requires'] += ['world-population-v3', 'computer-revelation-v1']
    if criminal:
        custom['requires'].append('criminal-world-v1')
        custom['default_locale'] = 'en'
        custom['catalogs'] = {'en': 'locales/en.json'}
        (folder/'locales').mkdir()
        write_json(folder/'locales/en.json', {'format_version': 1, 'locale': 'en',
            'messages': {'missions.criminal.details': CRIMINAL_DETAILS}})
    if social:
        custom['default_locale'] = 'en'
        custom['catalogs'] = {'en': 'locales/en.json'}
        (folder/'locales').mkdir()
        write_json(folder/'locales/en.json', {'format_version': 1, 'locale': 'en',
            'messages': {'missions.social.details': SOCIAL_DETAILS}})
    if reset_schedule:
        custom['requires'].append('security-reset-v3')
    if initialized:
        custom['requires'] = ['catalogs-v1', 'behaviors-v1', 'initialized-computers-v3', 'security-reset-v3']
    (folder / 'manifest.json').write_text(json.dumps(custom))
    if financial:
        prepare_financial(root, base)
    if social:
        retained = root/'retained-custom'
        shutil.copytree(folder, retained)
        retained_manifest = copy.deepcopy(custom)
        del retained_manifest['behaviors']['missions.generate']
        del retained_manifest['replacements']['org.hackerelite.base:missions.generate']
        write_json(retained/'manifest.json', retained_manifest)
        (retained/'scripts/population.lua').write_text('error("Known social world must not run population")')
        from gameplay_pack_fixture import gameplay_pack
        changed = gameplay_pack(root/'changed-social')
        changed['id'] = 'org.example.changed-social'
        changed['requires'] += [generation_feature, 'messageformat-v1']
        changed['dependencies'] = {'org.hackerelite.base': manifest['version']}
        declaration = copy.deepcopy(manifest['behaviors']['missions.generate'])
        declaration['script'] = 'scripts/flow.lua'
        changed['behaviors'] = {'rule': declaration}
        changed['replacements'] = {'org.hackerelite.base:missions.generate': 'rule'}
        write_json(root/'changed-social/manifest.json', changed)
        source = (base/manifest['behaviors']['missions.generate']['script']).read_text()
        source = source.replace('initial and date or date + 720 * 60', 'initial and date or date + 900')
        source = beginner_acceptance(source)
        source = source.replace('    payment = payment < 0 and -((-payment) // 100) * 100 or (payment // 100) * 100',
            '    payment = 888')
        source = social_live_rule(source, changed['id'], 'Reselected status é')
        (root/'changed-social/scripts/flow.lua').write_text(source)
        write_json(root/'changed-social/locales/en.json', {'format_version': 1, 'locale': 'en',
            'messages': {'missions.social.details': SOCIAL_DETAILS}})
        shutil.copytree(root/'changed-social', root/'changed-social-custom')
        changed['dependencies'][custom['id']] = custom['version']
        write_json(root/'changed-social-custom/manifest.json', changed)
        messages = json.loads((base/'locales/en.json').read_text())['messages']
        keys = ['missions.social-security.description.'+kind for kind in ['deceased', 'identity']]
        catalog, _ = translation_fixture(root/'social-catalog-after-save',
            identity='org.example.saved-social-catalog', namespace='org.hackerelite.base', locale='en',
            messages={key: replace_text(messages[key], 'Saved catalog : '+messages[key]) for key in keys}, replaces=keys)
        catalog['dependencies']['org.hackerelite.base'] = manifest['version']
        write_json(root/'social-catalog-after-save/manifest.json', catalog)
    if criminal:
        retained = root/'retained-custom'
        shutil.copytree(folder, retained)
        retained_manifest = copy.deepcopy(custom)
        del retained_manifest['behaviors']['missions.generate']
        del retained_manifest['replacements']['org.hackerelite.base:missions.generate']
        write_json(retained/'manifest.json', retained_manifest)
        (retained/'scripts/criminal.lua').write_text('error("Known criminal world must not run initialization")')
        from gameplay_pack_fixture import gameplay_pack
        changed = gameplay_pack(root/'changed-criminal')
        changed['id'] = 'org.example.changed-criminal'
        changed['requires'] += [generation_feature, 'messageformat-v1']
        changed['dependencies'] = {'org.hackerelite.base': manifest['version']}
        declaration = copy.deepcopy(manifest['behaviors']['missions.generate'])
        declaration['script'] = 'scripts/flow.lua'
        changed['behaviors'] = {'rule': declaration}
        changed['replacements'] = {'org.hackerelite.base:missions.generate': 'rule'}
        write_json(root/'changed-criminal/manifest.json', changed)
        source = (base/manifest['behaviors']['missions.generate']['script']).read_text()
        source = source.replace('initial and date or date + 720 * 60', 'initial and date or date + 900')
        source = beginner_acceptance(source)
        source = source.replace('    payment = payment < 0 and -((-payment) // 100) * 100 or (payment // 100) * 100',
            '    payment = 888')
        source = criminal_live_rule(source, changed['id'], 'Reselected conviction é')
        (root/'changed-criminal/scripts/flow.lua').write_text(source)
        write_json(root/'changed-criminal/locales/en.json', {'format_version': 1, 'locale': 'en',
            'messages': {'missions.criminal.details': CRIMINAL_DETAILS}})
        shutil.copytree(root/'changed-criminal', root/'changed-criminal-custom')
        changed['dependencies'][custom['id']] = custom['version']
        write_json(root/'changed-criminal-custom/manifest.json', changed)
        messages = json.loads((base/'locales/en.json').read_text())['messages']
        keys = ['missions.criminal.description.'+kind for kind in ['rival', 'hacker', 'clear']]
        catalog, _ = translation_fixture(root/'criminal-catalog-after-save',
            identity='org.example.saved-criminal-catalog', namespace='org.hackerelite.base', locale='en',
            messages={key: replace_text(messages[key], 'Saved catalog : '+messages[key]) for key in keys}, replaces=keys)
        catalog['dependencies']['org.hackerelite.base'] = manifest['version']
        write_json(root/'criminal-catalog-after-save/manifest.json', catalog)
    if initialized:
        from gameplay_pack_fixture import gameplay_pack
        folder = root / 'changed-initializer'
        changed = gameplay_pack(folder)
        changed['requires'].append('initialized-computers-v3')
        changed['dependencies'] = {'org.hackerelite.base': manifest['version']}
        declaration = copy.deepcopy(manifest['behaviors']['world.initialized-computers'])
        declaration['script'] = 'scripts/flow.lua'
        changed['behaviors'] = {'rule': declaration}
        changed['replacements'] = {'org.hackerelite.base:world.initialized-computers': 'rule'}
        write_json(folder / 'manifest.json', changed)
        (folder / 'scripts/flow.lua').write_text('error("Saved initialized facts must not execute this provider")')
        folder = root / 'changed-reset'
        changed = gameplay_pack(folder)
        changed['id'] = 'org.example.changed-reset'
        changed['requires'].append('security-reset-v3')
        changed['dependencies'] = {'org.hackerelite.base': manifest['version']}
        declaration = copy.deepcopy(manifest['behaviors']['world.security-reset'])
        declaration['script'] = 'scripts/flow.lua'
        changed['behaviors'] = {'rule': declaration}
        changed['replacements'] = {'org.hackerelite.base:world.security-reset': 'rule'}
        write_json(folder / 'manifest.json', changed)
        (folder / 'scripts/flow.lua').write_text('''return {
change_codes=function(i)return nil end,check=function(i)return nil end,
sweep=function()
 for i=0,host.computer_count()-1 do
  if host.computer_role(i)=="player-bank" then host.enable_all(i) end
 end
 return nil
end,
disconnect=function(cursor)return nil end,
next_deadline=function(date,initial)return date+7200 end}''')
    if academic:
        messages = json.loads((base/'locales/en.json').read_text())['messages']
        keys = ['missions.academic.description.'+kind for kind in ['degree','improve','downgrade','qualification']]
        catalog,_ = translation_fixture(root/'catalog-after-save', identity='org.example.saved-academic-catalog',
            namespace='org.hackerelite.base',locale='en',messages={key:'Saved catalog : '+messages[key] for key in keys},replaces=keys)
        catalog['dependencies']['org.hackerelite.base']=manifest['version']
        write_json(root/'catalog-after-save/manifest.json',catalog)


def snapshots(home):
    return {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in home.iterdir() if p.is_file()}


if __name__ == '__main__':
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    font = Path(__file__).resolve().parent / 'fixtures/calendar-fallback.ttf'
    retail = []
    if '--retail' in sys.argv:
        index = sys.argv.index('--retail')
        retail = [sys.argv[index + 1], str(Path(sys.argv[index + 2]).resolve(strict=True))]
    trace = '--financial-trace' in sys.argv
    career = '--career' in sys.argv
    financial = trace or career or '--financial' in sys.argv
    fixture = os.environ.get('HE_MISSION_FIXTURE')
    resume_paid = '--resume-paid' in sys.argv
    resume_knowledgeable = '--resume-knowledgeable' in sys.argv
    resume_uberskilled = '--resume-uberskilled' in sys.argv
    resume_career = '--resume-career' in sys.argv
    inspect_only = '--inspect-only' in sys.argv
    assert sum((resume_paid, resume_knowledgeable, resume_uberskilled, resume_career, inspect_only)) <= 1, 'Choose one checkpoint mode'
    career_phases = {'paid': 600, 'experienced': 720, 'knowledgeable': 330, 'uberskilled': 450,
                     'professional': 700, 'elite': 450, 'mage': 90}
    through_terminal = '--through-terminal' in sys.argv
    assert not through_terminal or career, 'Use --through-terminal with --career'
    upper_career_phases = {'mage': 1200, 'expert': 2200, 'veteran': 2600, 'techno-mage': 5000, 'terminal': 90}
    if through_terminal:
        career_phases.update(upper_career_phases)
    resume_stage = None
    if resume_career:
        index = sys.argv.index('--resume-career') + 1
        assert index < len(sys.argv), 'Supply a career checkpoint name'
        resume_stage = sys.argv[index]
    elif resume_knowledgeable:
        resume_stage = 'knowledgeable'
    elif resume_uberskilled:
        resume_stage = 'uberskilled'
    assert resume_stage is None or (career and resume_stage in career_phases), 'Invalid career checkpoint'
    reuse = resume_paid or resume_stage is not None or inspect_only
    assert not reuse or (fixture and financial), 'Continuation requires a retained financial fixture'
    if fixture:
        fixture = str(Path(fixture).resolve())
        Path(fixture).mkdir(parents=True, exist_ok=reuse)
    with nullcontext(fixture) if fixture else tempfile.TemporaryDirectory(prefix='hacker élite paid missions ') as directory:
        root = Path(directory)
        if not reuse:
            prepare(root, base, academic='--academic' in sys.argv, reset_schedule='--reset-schedule' in sys.argv,
                    initialized='--initialized' in sys.argv, social='--social' in sys.argv, criminal='--criminal' in sys.argv,
                    financial=financial)
        if career:
            from public_service_entry import entry_assets
            from remove_computer_journey import analyser_icons
            entry_assets(root)
            analyser_icons(root)
        scenarios = ['social-default','social-custom'] if '--social' in sys.argv else (['initialized-default', 'initialized-custom'] if '--initialized' in sys.argv else (
            ['reset-default', 'reset-custom'] if '--reset-schedule' in sys.argv else (
            ['academic-default', 'academic-custom'] if '--academic' in sys.argv else (
            ['encrypted-default', 'encrypted-custom'] if '--encrypted' in sys.argv else (
            ['deletion-default', 'deletion-custom'] if '--deletion' in sys.argv else ['default', 'custom'])))))
        if '--criminal' in sys.argv:
            scenarios = ['criminal-default', 'criminal-custom']
        if financial:
            scenarios = ['financial-trace-default', 'financial-trace-custom'] if trace else ['financial-default', 'financial-custom']
        if career:
            scenarios = ['financial-career-default']
        if '--scenario' in sys.argv:
            scenario = sys.argv[sys.argv.index('--scenario') + 1]
            assert scenario in scenarios, scenario
            scenarios = [scenario]
        for scenario in scenarios:
            command = [str(binary), str(root), str(data), str(base), str(font), scenario]
            continuing_career = career and (resume_paid or resume_stage is not None)
            if not inspect_only and not continuing_career:
                result = subprocess.run([*command, 'paid' if resume_paid else 'journey'], cwd=root, capture_output=True, text=True,
                                        timeout=1000 if financial or any(x in sys.argv for x in ['--encrypted', '--academic', '--reset-schedule', '--initialized', '--social', '--criminal']) else 360)
                print(result.stdout, end='', flush=True)
                assert 'mission-journey-private-key' not in result.stdout + result.stderr
                assert result.returncode == 0, result.stderr
            if '--initialized' in sys.argv and scenario.endswith('custom'):
                (root / 'custom/scripts/initialized.lua').write_text('error("Saved initialized facts must not execute this provider")')
            if not continuing_career:
                before = snapshots(root / (scenario + '-profiles'))
                result = subprocess.run([*command, 'restart', *retail], cwd=root, capture_output=True, text=True,
                                        timeout=300 if financial or any(x in sys.argv for x in ['--academic', '--reset-schedule', '--initialized', '--social', '--criminal']) else 90)
                print(result.stdout, end='', flush=True)
                assert result.returncode == 0, result.stderr
                assert snapshots(root / (scenario + '-profiles')) == before, 'Fresh-process UI inspection wrote storage'
            if career:
                first = list(career_phases).index(resume_stage or 'paid')
                phases = list(career_phases.items())[first:]
                for mode, timeout in phases:
                    checkpoint = root / f'{scenario}-{mode}-profiles'
                    before_checkpoint = snapshots(checkpoint)
                    advance = through_terminal and mode in upper_career_phases and mode != 'terminal'
                    command_mode = 'advance-' + mode if advance else mode
                    result = subprocess.run([*command, command_mode], cwd=root, capture_output=not advance,
                                            text=True, timeout=timeout)
                    if result.stdout:
                        print(result.stdout, end='', flush=True)
                    assert result.returncode == 0, f'{mode} exited {result.returncode} {result.stderr or ""}'.rstrip()
                    assert snapshots(checkpoint) == before_checkpoint, f'Reopening the {mode} career wrote storage'
            if '--social' in sys.argv or '--criminal' in sys.argv or (financial and not career):
                result = subprocess.run([*command, 'reselected', *retail], cwd=root, capture_output=True, text=True, timeout=600)
                print(result.stdout, end='', flush=True)
                assert 'mission-journey-private-key' not in result.stdout + result.stderr
                assert result.returncode == 0, result.stderr
                assert snapshots(root / (scenario + '-profiles')) == before, 'Reselected record rule wrote storage'
            if '--initialized' in sys.argv:
                if scenario.endswith('custom'):
                    custom_path = root / 'custom/manifest.json'
                    selected = json.loads(custom_path.read_text())
                    del selected['behaviors']['world.security-reset']
                    del selected['replacements']['org.hackerelite.base:world.security-reset']
                    write_json(custom_path, selected)
                result = subprocess.run([*command, 'reselected'], cwd=root, capture_output=True, text=True, timeout=300)
                print(result.stdout, end='', flush=True)
                assert 'mission-journey-private-key' not in result.stdout + result.stderr
                assert result.returncode == 0, result.stderr
                assert snapshots(root / (scenario + '-profiles')) == before, 'Reselected recurring rule wrote storage'
        print(', '.join(scenarios) + ' paid UI journeys and fresh-process persistence passed')
