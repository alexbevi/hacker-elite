# SPDX-License-Identifier: GPL-3.0-or-later
"""Checked reset publication, connection handoff and fresh-process records."""
import copy
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from archive_probe import archive
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack
from security_reset import computer, reference, WORDS


def fixtures(root, base):
    dataset = root / 'dataset'
    dataset.mkdir()
    scenarios = Path(__file__).parent / "lua/scenarios"
    for name in ("recent_hack_dispatch.lua", "recent_hack_restart.lua", "security_reset_dispatch.lua"):
        shutil.copyfile(scenarios / name, root / name)
    gateway = (b'Columns\nnumgateways 1\nGateway ALPHA       \n0 4 4 0 2 7 200 200 Test\n'
               b'cpu 1 2 3 4 5 6 7 8\nmem 1 2 3 4 5 6 7 8\nsec 1 2 3 4\nmodem 1 2\npower 3 4\n')
    for name in ['data', 'graphics', 'loading', 'sounds', 'music', 'fonts']:
        entries = [('data/wordlist.txt', WORDS), ('data/lua-reset.txt', b'lua'),
                   ('data/gatewaydefs.txt', gateway)] if name == 'data' else []
        (dataset / f'{name}.dat').write_bytes(archive(entries))
    model = json.loads((base / 'manifest.json').read_text())
    reset = behavior_script(base, 'world.security-reset').read_text()
    security = behavior_script(base, 'world.security').read_text()
    custom = '''local function f(lost)
host.password(1,host.account_index(1,"reader"),"Lua reset β");host.enable(1,1)
if lost then host.lost_login(1) end;host.random(7,7);return nil end
return {change_codes=function(i)return nil end,check=function(i)return nil end,sweep=function()return f(false)end,disconnect=function(c)return f(true)end,
next_deadline=function(d,i)return d+7 end}'''
    scripts = {
        'custom': ('world.security-reset', 'security-reset-v3', custom),
        'paths': ('world.security-reset', 'security-reset-v3', reset.replace('data/wordlist.txt', 'data/lua-reset.txt')),
        'reset-error': ('world.security-reset', 'security-reset-v3', reset.replace('host.enable_all(i)', 'host.enable_all(i);error("reset-publication-private-marker")')),
        'module': ('world.security-reset', 'security-reset-v3', 'error("reset-publication-private-marker")'),
        'recurring': ('world.security-reset', 'security-reset-v3', '''local function f()
host.password(1,host.account_index(1,"admin"),"Lua "..host.random(1,100000));host.enable_all(1);return nil end
return {change_codes=function(i)return nil end,check=function(i)return nil end,sweep=f,disconnect=function(c)
if c-(host.route_count()-1)//2<0 then return nil end;return f()end,
next_deadline=function(d,i)return d+(i and 3 or 9)end}'''),
        'cadence-error': ('world.security-reset', 'security-reset-v3', reset.replace(
            'return initial and date or date + 480 * 60', 'if not initial then error("reset-publication-private-marker") end;return date')),
        'later-error': ('missions.expire', 'mission-expiry-v1', '''return {expire=function()
error("reset-publication-private-marker") end,next_deadline=function(d,i)return d+99999 end}'''),
        'bypass': ('world.security', 'world-security-v10', 'local saw_disabled=false\n' + security.replace(
            'if host.has_computer() then', 'if host.has_computer() then\nif host.system_count()>0 and not host.system_enabled(0) then saw_disabled=true end').replace(
            'host.system_bypassed(i))', 'host.system_bypassed(i) or (i==2 and not saw_disabled))')),
    }
    for name in ['describe-error', 'describe-shape', 'describe-meta']:
        source = 'local saw_disabled=false\n' + security
        source = source.replace('if host.has_computer() then', '''if host.has_computer() then
if host.system_count()>0 then
 if not host.system_enabled(0) then saw_disabled=true
 elseif saw_disabled then ''' + ('error("reset-publication-private-marker")' if name == 'describe-error' else '') + ''' end
end''')
        if name == 'describe-shape':
            source = source.replace('for i = 0, host.system_count() - 1 do',
                'if saw_disabled and host.system_enabled(0) then host.system(9,1,true,false) end\nfor i = 0, host.system_count() - 1 do')
        if name == 'describe-meta':
            source = source.replace('host.trace_speed(), host.trace_action())',
                'host.trace_speed()+(saw_disabled and host.system_count()>0 and host.system_enabled(0) and 1 or 0), host.trace_action())')
        scripts[name] = ('world.security', 'world-security-v10', source)
    scripts['recurring-new'] = ('world.security-reset', 'security-reset-v3', scripts['recurring'][2].replace('or 9', 'or 17'))
    for name, body in {
        'reset-handler-legacy': 'host.apply(); host.reschedule(host.next_deadline())',
        'reset-handler-defer': 'host.reschedule(host.security_reset_deadline(deadline) + 45)',
        'reset-handler-error': 'host.sweep_security(); host.reschedule(deadline)',
    }.items():
        source = ('return {accepts=function(payload) return payload=="" end,'
                  f'dispatch=function(_, deadline) {body}; return nil end}}')
        scripts[name] = ('events.security-reset', 'security-reset-v3', source)
    scripts['reset-handler-incomplete'] = (
        'events.security-reset', 'security-reset-effects-v1',
        'return {accepts=function(payload) return payload=="" end, '
        'dispatch=function(_, date) host.prepare_security_reset(); '
        'host.reschedule(host.security_reset_deadline(date)); return nil end}',
    )
    scripts['reset-compat-immediate'] = scripts['reset-handler-legacy']
    scripts['reset-compat-staged'] = (
        'events.security-reset', 'security-reset-effects-v1',
        scripts['reset-handler-incomplete'][2].replace(
            'host.reschedule', 'host.complete_security_reset(); host.reschedule'),
    )
    scripts['reset-compat-bad-cadence'] = scripts['reset-compat-staged']
    legacy_flows = {
        'reset-compat-flow-incomplete': 'host.prepare_security_reset()',
        'reset-compat-flow-failed': 'host.prepare_security_reset(); host.complete_security_reset(); '
                                    'error("reset-publication-private-marker")',
    }
    for name in legacy_flows:
        scripts[name] = scripts['reset-handler-legacy']
    selected_reset = """
local rule = "org.example.flow:alternate.sweep"
return {
  accepts = function(payload) return payload == "" end,
  dispatch = function()
    host.select_security_reset(rule)
    host.complete_security_reset()
    host.reschedule(host.event_deadline(rule))
    return nil
  end
}
"""
    for name in ('reset-handler-selected', 'reset-handler-selected-failure', 'reset-handler-registered'):
        scripts[name] = ('events.security-reset', 'pack-security-reset-effects-v1', selected_reset)
    recent_hacks = '''return {next_deadline=function(d,y,m,n,i)return d+(i and 7 or 17)end,
update=function(day,recent,current,previous)
    host.counters(math.max(0,recent-39),current,0)
    return nil
end}'''
    scripts['recent-hacks-legacy'] = ('world.recent-hacks', 'recent-hacks-v1', recent_hacks)
    traversal_scripts = {
        'recent-hacks-legacy-reversed': 'for index = count, 1, -1 do host.update_counter(index) end',
        'recent-hacks-legacy-incomplete': 'if count > 0 then host.update_counter(1) end',
    }
    ordered_counters = 'local visited = 0\n' + recent_hacks.replace(
        'host.counters(math.max(0,recent-39),current,0)',
        'visited = visited + 1\n    host.counters(visited, current, previous)')
    for name in traversal_scripts:
        scripts[name] = ('world.recent-hacks', 'recent-hacks-v1', ordered_counters)
    recent_hosts = '''return {next_deadline=function(d,y,m,n,i)return d+(i and 7 or 17)end,
update_hosts=function(day,count)
    for index=1,count do
        local current=host.current_period(index)
        host.set_counters(index, math.max(0,host.recent(index)-39),current,0)
    end
    return nil
end}'''
    def selected_counters(update, successor="host.event_deadline(rule)"):
        return f"""local rule = "org.example.flow:alternate.counters"
return {{
  accepts = function(payload) return payload == "" end,
  dispatch = function(_, deadline)
    {update}
    host.reschedule({successor})
    return nil
  end
}}
"""

    scripts['recent-hacks-selected-staged'] = (
        'events.recent-hack-check', 'pack-recent-hack-effects-v1',
        selected_counters('for _ = 1, host.select_recent_hack_updates(rule) do host.apply_recent_hack_update() end'))
    direct_update = 'host.update_recent_hack_counters(rule)'
    scripts['recent-hacks-selected'] = (
        'events.recent-hack-check', 'pack-recent-hack-effects-v2', selected_counters(direct_update))
    scripts['recent-hacks-selected-failure'] = (
        'events.recent-hack-check', 'pack-recent-hack-effects-v2', selected_counters(direct_update, 'deadline'))
    old_handler = """return {
  accepts = function(payload) return payload == "" end,
  dispatch = function(_, deadline)
    %s
    return nil
  end
}
"""
    immediate = "host.apply(); host.reschedule(host.next_deadline())"
    for name, feature, body in (
        ('recent-hacks-compat-immediate', 'recent-hacks-v1', immediate),
        ('recent-hacks-compat-staged', 'recent-hack-effects-v1',
         'for _ = 1, host.prepare_recent_hack_updates() do host.apply_recent_hack_update() end; '
         'host.reschedule(host.recent_hack_deadline(deadline))'),
        ('recent-hacks-compat-indexed', 'recent-hack-event-counters-v1',
         'host.apply_recent_hack_rule(host.recent_hack_day(), host.recent_hack_count()); '
         'host.reschedule(host.next_deadline())'),
        ('recent-hacks-compat-bad-cadence', 'recent-hacks-v1', immediate),
    ):
        scripts[name] = ('events.recent-hack-check', feature, old_handler % body)
    legacy_recent_hack_flows = {
        'recent-hacks-compat-flow-incomplete': 'assert(host.prepare_recent_hack_updates() > 1); '
                                             'host.apply_recent_hack_update()',
        'recent-hacks-compat-flow-failed': 'for _ = 1, host.prepare_recent_hack_updates() do '
                                         'host.apply_recent_hack_update() end; while true do end',
    }
    for name in legacy_recent_hack_flows:
        scripts[name] = scripts['recent-hacks-compat-immediate']
    scripts['recent-hacks-custom'] = ('world.recent-hacks', 'recent-hacks-v1', recent_hosts)
    scripts['recent-hacks-error'] = ('world.recent-hacks', 'recent-hacks-v1', recent_hosts.replace(
        'current,0)\n', 'current,0)\n        if current==10 then host.set_counters(index,0,0,0) end\n'))
    scripts['recent-hacks-deadline-error'] = ('world.recent-hacks', 'recent-hacks-v1', recent_hacks.replace(
        'return d+(i and 7 or 17)', 'if not i then error("reset-publication-private-marker") end; return d + 7 '))
    scripts['recent-hacks-defer'] = ('events.recent-hack-check', 'recent-hacks-v1', '''return {
accepts=function(payload) return payload=="" end,
dispatch=function(_,deadline) host.reschedule(host.recent_hack_deadline(deadline)+45); return nil end}''')
    indexed = '''return {
accepts=function(payload) return payload=="" end,
dispatch=function(_, deadline)
    assert(host.recent_hack_day() > 1)
    for index=1,host.recent_hack_count() do
        local current, previous = host.current_period(index), host.previous_period(index)
        if current==20 and previous==4 then
            host.set_counters(index, host.recent(index)+1, current, previous)
        end
    end
    host.reschedule(deadline+604800)
    return nil
end}'''
    scripts['recent-hacks-incomplete'] = ('events.recent-hack-check', 'recent-hack-effects-v1', '''return {
accepts=function(payload) return payload=="" end,
dispatch=function(_, deadline)
    assert(host.prepare_recent_hack_updates() > 1)
    host.apply_recent_hack_update()
    host.reschedule(host.recent_hack_deadline(deadline))
    return nil
end}''')
    scripts['recent-hacks-indexed'] = ('events.recent-hack-check', 'recent-hack-event-counters-v1', indexed)
    scripts['recent-hacks-indexed-denied'] = ('events.recent-hack-check', 'recent-hacks-v1', indexed)
    for name, statement in (
        ('recent-hacks-indexed-duplicate', 'host.set_counters(index,0,0,0)'),
        ('recent-hacks-indexed-mixed', 'host.apply_recent_hack_rule(host.recent_hack_day(),host.recent_hack_count())'),
        ('recent-hacks-indexed-late', 'host.reschedule(deadline-1)'),
    ):
        source = indexed.replace('host.set_counters(index, host.recent(index)+1, current, previous)',
                                 'host.set_counters(index, host.recent(index)+1, current, previous)\n            ' + statement)
        scripts[name] = ('events.recent-hack-check', 'recent-hack-event-counters-v1', source)
    scripts['recent-hacks-seed-off'] = (
        'world.recent-hacks-opening', 'world-schedule-seed-selection-v3',
        'return {seed_allowed=function(known, count) assert(known and count > 0); return false end}')
    scripts['recent-hacks-seed-unexpected'] = (
        'world.recent-hacks-opening', 'world-schedule-seed-selection-v3',
        'return {seed_allowed=function() error("Saved recent-hack events bypass eligibility") end}')
    stock_path = model['behaviors']['world.recent-hacks']['script']
    stock = (base / stock_path).read_text(encoding='utf-8')
    predicate = 'if host.is_computer(index) then'
    assert stock.count(predicate) == 1
    host_selection = stock.replace(predicate, 'if host.host_address(index) == "127.0.0.1" then')
    scripts['recent-hacks-host-selection'] = (
        'world.recent-hacks', 'recent-hack-host-selection-v1', host_selection)
    write = 'host.set_counters(index, updated_counters(day, recent, current, previous))'
    assert host_selection.count(write) == 1
    scripts['recent-hacks-host-duplicate'] = (
        'world.recent-hacks', 'recent-hack-host-selection-v1',
        host_selection.replace(write, write + '\n            ' + write))
    for name, (target, feature, source) in scripts.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest['requires'].append(feature)
        if feature == 'pack-recent-hack-effects-v2':
            manifest['requires'].append('pack-recent-hack-effects-v1')
        if feature in {'security-reset-effects-v1', 'pack-security-reset-effects-v1'}:
            manifest['requires'].append('security-reset-v3')
        if feature in {'pack-security-reset-effects-v1', 'pack-recent-hack-effects-v1', 'pack-recent-hack-effects-v2'}:
            manifest['requires'].append('pack-event-cadence-v1')
        if feature in {'recent-hack-event-counters-v1', 'recent-hack-effects-v1', 'pack-recent-hack-effects-v1',
                       'recent-hack-host-selection-v1', 'pack-recent-hack-effects-v2'}:
            manifest['requires'].append('recent-hacks-v1')
        manifest['dependencies'] = {'hacker-elite': model['version']}
        declaration = copy.deepcopy(model['behaviors'][target])
        declaration['script'] = 'scripts/flow.lua'
        declaration.pop('imports', None)
        declaration.pop('event_effect', None)
        if target == 'world.recent-hacks':
            legacy = name in {'recent-hacks-legacy', 'recent-hacks-deadline-error'} or name in traversal_scripts
            exports = declaration['exports']
            exports.pop('update_hosts' if legacy else 'update')
            exports['update' if legacy else 'update_hosts'].pop('optional')
        manifest['behaviors'] = {'rule': declaration}
        if name == 'reset-handler-registered':
            manifest['requires'].append('pack-security-reset-effects-v2')
            manifest['behaviors']['events.alternate-sweep'] = dict(declaration, event_effect='security-reset')
            manifest['behaviors']['events.unregistered-sweep'] = dict(declaration)
        if name in {'recent-hacks-selected', 'recent-hacks-selected-staged'}:
            manifest['behaviors']['events.alternate-counters'] = dict(
                declaration, event_effect='recent-hack-update')
        manifest['replacements'] = {f'hacker-elite:{target}': 'rule'}
        reset_compatibility = name.startswith('reset-compat-')
        if feature == 'pack-security-reset-effects-v1' or reset_compatibility:
            alternate = copy.deepcopy(model['behaviors']['world.security-reset'])
            alternate['script'] = 'scripts/sweep.lua'
            manifest['behaviors']['alternate.sweep'] = alternate
            sweep = scripts['recurring'][2]
            if name == 'reset-handler-selected-failure':
                sweep = sweep.replace('host.enable_all(1);return nil',
                                      'host.enable_all(1);error("reset-publication-private-marker")')
            if name == 'reset-compat-bad-cadence':
                sweep = sweep.replace('return d+(i and 3 or 9)', 'return d')
            (folder / alternate['script']).write_text(sweep)
        if reset_compatibility:
            selector = 'world.security-reset-compatibility'
            manifest['requires'].append('security-reset-rule-selector-v1')
            manifest['behaviors']['compatibility'] = dict(model['behaviors'][selector], script='scripts/compatibility.lua')
            manifest['replacements'][f'hacker-elite:{selector}'] = 'compatibility'
            (folder / 'scripts/compatibility.lua').write_text(
                'return {select = function() host.bind("org.example.flow:alternate.sweep"); return nil end}',
                encoding='utf-8')
        if name in legacy_flows:
            target = 'world.security-reset-legacy-flow'
            flow = dict(model['behaviors'][target], script='scripts/legacy-reset.lua')
            flow.pop('imports', None)
            manifest['requires'].append('legacy-security-reset-flow-v1')
            manifest['behaviors']['legacy-reset'] = flow
            manifest['replacements'][f'hacker-elite:{target}'] = 'legacy-reset'
            (folder / flow['script']).write_text(
                f'return {{run = function() {legacy_flows[name]}; return nil end}}', encoding='utf-8')
        compatibility = name.startswith('recent-hacks-compat-')
        if feature in {'pack-recent-hack-effects-v1', 'pack-recent-hack-effects-v2'} or compatibility:
            alternate = copy.deepcopy(model['behaviors']['world.recent-hacks'])
            alternate['script'] = 'scripts/counters.lua'
            del alternate['exports']['update']
            alternate['exports']['update_hosts'].pop('optional')
            manifest['behaviors']['alternate.counters'] = alternate
            source_rule = recent_hosts
            if name == 'recent-hacks-compat-bad-cadence':
                source_rule = source_rule.replace('return d+(i and 7 or 17)', 'return d')
            (folder / alternate['script']).write_text(source_rule)
        if compatibility:
            selector = 'world.recent-hacks-compatibility'
            manifest['requires'].append('recent-hack-rule-selector-v1')
            manifest['behaviors']['compatibility'] = dict(model['behaviors'][selector], script='scripts/compatibility.lua')
            manifest['replacements'][f'hacker-elite:{selector}'] = 'compatibility'
            (folder / 'scripts/compatibility.lua').write_text(
                'return {select = function() host.bind("org.example.flow:alternate.counters"); return nil end}',
                encoding='utf-8')
        if name in legacy_recent_hack_flows:
            flow_target = 'world.recent-hacks-legacy-flow'
            flow = dict(model['behaviors'][flow_target], script='scripts/legacy-counters.lua')
            flow.pop('imports', None)
            manifest['requires'].append('legacy-recent-hack-flow-v1')
            manifest['behaviors']['legacy-counters'] = flow
            manifest['replacements'][f'hacker-elite:{flow_target}'] = 'legacy-counters'
            (folder / flow['script']).write_text(
                f'return {{run = function() {legacy_recent_hack_flows[name]}; return nil end}}', encoding='utf-8')
        if name in traversal_scripts:
            traversal = 'world.recent-hack-traversal'
            flow = dict(model['behaviors'][traversal], script='scripts/traversal.lua')
            manifest['requires'].append('recent-hack-traversal-v1')
            manifest['behaviors']['traversal'] = flow
            manifest['replacements'][f'hacker-elite:{traversal}'] = 'traversal'
            (folder / flow['script']).write_text(
                f'return {{run = function(count) {traversal_scripts[name]}; return nil end}}', encoding='utf-8')
        write_json(folder / 'manifest.json', manifest)
        (folder / 'scripts/flow.lua').write_text(source)
    seed = 12345
    for _ in range(12):
        seed ^= seed >> 13
        seed ^= (seed << 21) & 0xffffffff
        seed ^= seed >> 11
    write_json(root / 'expected.json', {
        'default': reference([computer()], 12345),
        'social': reference([computer(type=0, address='653.76.235.432')], 12345),
        'paths': reference([computer()], 12345, words=b'lua'),
        'caught': reference([computer()], seed),
        'multiple': reference([computer(0, name='Fixture Public', type=1, systems=[]),
                               computer(1, name='Fixture Internal'), computer(2, name='A Peer', type=4)], 12345),
    })
    schedule = {'default': [], 'recurring': []}
    seed = 12345
    for _ in range(5):
        value = reference([computer()], seed)
        seed = value['after']
        schedule['default'].append({'password': value['passwords'][0][2], 'seed': seed})
    seed = 12345
    for _ in range(5):
        seed ^= seed >> 13
        seed ^= (seed << 21) & 0xffffffff
        seed ^= seed >> 11
        schedule['recurring'].append({'password': 'Lua ' + str(1 + ((seed * 0xDEADBF03) & 0xffffffff) % 100000), 'seed': seed})
    write_json(root / 'schedule-expected.json', schedule)


def named_reset_pack(base, directory, source):
    shutil.copytree(base, directory)
    manifest = json.loads((directory / 'manifest.json').read_text())
    rule = 'world.fixture-reset'
    declaration = dict(manifest['behaviors']['world.security-reset'], script='src/game/world/fixture_reset.lua')
    manifest['behaviors'][rule] = declaration
    (directory / declaration['script']).write_text(source, encoding='utf-8')
    policy = manifest['behavior_modules']['security_reset_policy']['script']
    (directory / policy).write_text(f'return {{ rule = "{rule}" }}\n', encoding='utf-8')
    write_json(directory / 'manifest.json', manifest)


def run(command):
    result = subprocess.run(command, capture_output=True, text=True, timeout=150)
    assert 'reset-publication-private-marker' not in result.stdout + result.stderr
    print(result.stdout, end='', flush=True)
    assert result.returncode == 0, result.stderr


if __name__ == '__main__':
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='hacker élite reset publication ') as directory:
        root = Path(directory)
        fixtures(root, base)
        command = [str(binary), str(data), str(base), str(root)]
        schedule = '--schedule' in sys.argv
        recent_hacks = '--recent-hacks' in sys.argv
        mode = 'schedule' if schedule else 'recent-hacks' if recent_hacks else None
        if schedule:
            named_reset_pack(base, root / 'named-reset', behavior_script(root / 'recurring', 'rule').read_text())
        run([*command, mode] if mode else command)
        if recent_hacks:
            bodies = [json.loads(p.read_bytes()[8:-4]) for p in (root / 'recent-hacks-saved').glob('Agent.state[01]')]
            newest = max(bodies, key=lambda body: body['state']['generation'])
            assert newest['version'] == 148
            events = newest['state']['world_schedule']['events']
            checks = [event for event in events if event['kind'] == 'pack-stateless' and
                      event['pack']['name'] == 'recent-hack-check']
            assert len(checks) == 1 and checks[0]['pack'] == dict(
                owner='hacker-elite', name='recent-hack-check', payload='')
        if schedule:
            import struct
            import zlib
            folder = root / 'periodic-legacy-saved'
            for path in folder.glob('Agent.state[01]'):
                body = json.loads(path.read_bytes()[8:-4])
                body['version'] = 18
                # Keep the fixture's field set at the claimed historical version.
                for key in ['initialized_world', 'criminal', 'high_security_hacks', 'financial', 'progress', 'news']:
                    body['state'].pop(key, None)
                for key in ['instance_id', 'proximity', 'definition_value']:
                    body['state']['gateway'].pop(key, None)
                if body['state']['company_world'] is not None:
                    for computer in body['state']['company_world']['computers']:
                        for key in ['cypher_difficulty', 'high_security', 'logs']:
                            computer.pop(key, None)
                body['state']['world_schedule'].pop('mission_due_enabled',None)
                events = []
                for event in body['state']['world_schedule']['events']:
                    kind = event.get('pack', {}).get('name', event['kind'])
                    if kind in {'security-reset', 'mission-due-check', 'recent-hack-check'}:
                        continue
                    if kind in {'mission-generation', 'offer-expiry', 'loan-interest'}:
                        event.pop('pack', None)
                        event['kind'] = kind
                    events.append(event)
                body['state']['world_schedule']['events'] = events
                payload = b'HESESS01' + json.dumps(body, ensure_ascii=False, separators=(',', ':')).encode()
                path.write_bytes(payload + struct.pack('<I', zlib.crc32(payload)))
        before = {str(p.relative_to(root)): (p.read_bytes(), p.stat().st_mtime_ns)
                  for folder in root.glob('*-saved') for p in folder.rglob('*') if p.is_file()}
        assert before
        run([*command, f'{mode}-restart' if mode else 'restart'])
        if recent_hacks:
            source_pack = shutil.copytree(base, root / 'edited-source-pack')
            cadence = behavior_script(source_pack, 'world.recent-hacks')
            source = cadence.read_text(encoding='utf-8')
            original = 'return date + 7 * 86400 end'
            assert source.count(original) == 1
            cadence.write_text(source.replace(original, 'return date + 7 * 86400 + 90 end'), encoding='utf-8')
            run([str(binary), str(data), str(source_pack), str(root), 'recent-hacks-source-edit'])
        assert before == {str(p.relative_to(root)): (p.read_bytes(), p.stat().st_mtime_ns)
                          for folder in root.glob('*-saved') for p in folder.rglob('*') if p.is_file()}, 'Reset restore saved implicitly'
