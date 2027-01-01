# SPDX-License-Identifier: GPL-3.0-or-later
"""Saved NPC trace attempts through checked world publication."""
import copy
import json
import re
import shutil
from pathlib import Path
import subprocess
import sys
import tempfile
from archive_probe import archive
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack

if __name__=="__main__":
    binary,data,base=map(lambda p:Path(p).resolve(),sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="he npc publication é ") as folder:
        root=Path(folder);dataset=root/'dataset';dataset.mkdir()
        scenario = Path(__file__).parent / "lua/scenarios/npc_attempt_dispatch.lua"
        shutil.copyfile(scenario, root / scenario.name)
        for name in ['data','graphics','loading','sounds','music','fonts']:
            entries=[('data/wordlist.txt',b'amber birch cedar dawn ember')] if name=='data' else []
            (dataset/(name+'.dat')).write_bytes(archive(entries))
        m=gameplay_pack(root/'late');model=json.loads((base/'manifest.json').read_text())
        m['id']='org.example.late-npc';m['requires'].append('caught-legal-v1');m['dependencies']={'hacker-elite':model['version']}
        d=copy.deepcopy(model['behaviors']['world.caught-legal']);d['script']='scripts/flow.lua'
        m['behaviors']={'legal':d};m['replacements']={'hacker-elite:world.caught-legal':'legal'}
        write_json(root/'late/manifest.json',m)
        source=behavior_script(base, 'world.caught-legal').read_text().replace('return nil','error("npc-attempt-private")')
        (root/'late/scripts/flow.lua').write_text(source)
        for name,target,feature,source in [
            ('suppressed','world.caught-immediate','caught-immediate-v2',behavior_script(base, 'world.caught-immediate').read_text().replace('return status == 0','return false')),
            ('player','world.log-trace','log-trace-v2',behavior_script(base, 'world.log-trace').read_text()),
            ('forced','world.caught-response','caught-response-v3',behavior_script(base, 'world.caught-response').read_text().replace('if action & 1 ~= 0 and host.target_matches() then','if host.target_matches() then')),
            ('retained','missions.npc-attempt','npc-mission-attempt-v1','return {attempt=function()host.trace();return false end}'),
            ('rejected','missions.npc-attempt','npc-mission-attempt-v1','return {attempt=function() error("npc-attempt-private") end}'),
            ('attempt-queue-second', 'missions.npc-attempt-queue', 'npc-attempt-queue-selection-v1',
             'return {select = function(count) assert(count == 2 and host.mission_type(2) == 3); return 2 end}'),
            ('attempt-queue-invalid', 'missions.npc-attempt-queue', 'npc-attempt-queue-selection-v1',
             'return {select = function(count) return count + 1 end}'),
            ('attempt-queue-legacy-zero', 'missions.npc-attempt-queue', 'npc-attempt-queue-selection-v1',
             'return {select = function() return 0 end}'),
            ('trace-only', 'missions.npc-trace-consequences', None,
             'return {run=function() assert(host.caught_allowed()); return nil end}'),
            ('partial-caught', 'missions.npc-trace-consequences', None, """return {run=function()
                assert(host.caught_allowed())
                host.apply_prefix()
                host.apply_connection()
                return nil
            end}"""),
            ('early-legal', 'missions.npc-trace-consequences', None,
             'return {run=function() host.apply_legal(); return nil end}'),
        ]:
            path=root/name;p=gameplay_pack(path);p['id']='org.example.'+name
            if feature:
                p['requires'].append(feature)
            p['dependencies']={'hacker-elite':model['version']}
            declaration=copy.deepcopy(model['behaviors'][target]);declaration['script']='scripts/flow.lua'
            p['behaviors']={'rule':declaration};p['replacements']={'hacker-elite:'+target:'rule'}
            write_json(path/'manifest.json',p)
            if name=='player':
                source='local m=(function() '+source+' end)();m.attribute=function()return 2 end;return m'
            (path/'scripts/flow.lua').write_text(source)
        selected_attempt = 'host.complete_npc_attempt(host.select_npc_attempt("org.example.flow:attempt.alternate"))'
        staged_attempt = 'host.complete_npc_attempt(host.prepare_npc_attempt(investigator))'
        legacy_flow = 'host.complete_npc_attempt(host.prepare_npc_attempt())'
        legacy_flows = {
            'attempt-compat-flow-replacement': legacy_flow,
            'attempt-compat-flow-omitted': '',
            'attempt-compat-flow-incomplete': 'host.prepare_npc_attempt()',
            'attempt-compat-flow-reject': legacy_flow + '; error("npc-attempt-private")',
        }
        queue_handlers = {
            'attempt-authored-queue-second': ('org.example.flow:queue', 2),
            'attempt-authored-queue-decline': ('org.example.flow:queue', 0),
            'attempt-authored-queue-foreign': ('unrelated:queue', 2),
        }
        for name, body in {
            **{
                name: 'host.complete_npc_attempt(host.select_npc_attempt_rules("missions.npc-attempt", '
                      f'{json.dumps(rule)}))'
                for name, (rule, _) in queue_handlers.items()
            },
            'attempt-selected-retain': selected_attempt,
            'attempt-selected-reject': selected_attempt + '; error("npc-attempt-private")',
            'attempt-handler-legacy': 'host.apply()',
            'attempt-handler-defer': 'host.reschedule(deadline + 45)',
            'attempt-handler-mismatch': 'host.attempt_npc_mission(investigator .. " different")',
            'attempt-handler-duplicate': 'host.attempt_npc_mission(investigator); host.apply()',
            'attempt-handler-incomplete': 'host.prepare_npc_attempt(investigator)',
            'attempt-handler-inverted': 'host.complete_npc_attempt(not host.prepare_npc_attempt(investigator))',
            'attempt-compat-original': 'host.apply()',
            'attempt-compat-immediate': 'host.attempt_npc_mission(investigator)',
            'attempt-compat-staged': staged_attempt,
            'attempt-compat-reject': staged_attempt + '; error("npc-attempt-private")',
            **dict.fromkeys(legacy_flows, 'host.apply()'),
        }.items():
            path = root / name
            pack = gameplay_pack(path)
            pack['dependencies'] = {'hacker-elite': model['version']}
            named = name.startswith('attempt-selected-')
            compatibility = name.startswith('attempt-compat-')
            if name in {'attempt-handler-incomplete', 'attempt-handler-inverted',
                        'attempt-compat-staged', 'attempt-compat-reject'}:
                pack['requires'].append('npc-attempt-effects-v1')
            event = 'events.npc-attempt'
            pack['behaviors'] = {'event': dict(model['behaviors'][event], script='scripts/flow.lua')}
            pack['behaviors']['event'].pop('event_effect', None)
            pack['behaviors']['event'].pop('imports', None)
            if name == 'attempt-handler-legacy':
                pack['behaviors']['events.copied-attempt'] = dict(
                    pack['behaviors']['event'], event_effect='npc-attempt')
                pack['behaviors']['events.unregistered-attempt'] = dict(pack['behaviors']['event'])
            pack['replacements'] = {f'hacker-elite:{event}': 'event'}
            if named or compatibility or 'npc-attempt-effects-v1' in pack['requires']:
                pack['requires'].append('npc-mission-attempt-v1')
            if named:
                pack['requires'].append('pack-npc-attempt-effects-v1')
            if compatibility:
                selector = 'missions.npc-attempt-compatibility'
                pack['requires'].append('npc-attempt-rule-selector-v1')
                pack['behaviors']['selector'] = dict(model['behaviors'][selector], script='scripts/select.lua')
                pack['replacements'][f'hacker-elite:{selector}'] = 'selector'
                (path / 'scripts/select.lua').write_text(
                    f'return {{select=function() host.bind("{pack["id"]}:attempt.alternate"); return nil end}}')
            if name in legacy_flows:
                target = 'missions.npc-attempt-legacy-flow'
                flow = dict(model['behaviors'][target], script='scripts/legacy.lua')
                flow.pop('imports')
                pack['requires'].append('legacy-npc-attempt-flow-v1')
                pack['behaviors']['legacy'] = flow
                pack['replacements'][f'hacker-elite:{target}'] = 'legacy'
                (path / flow['script']).write_text(
                    f'return {{run=function() {legacy_flows[name]}\nreturn nil end}}')
            if name in queue_handlers:
                _, slot = queue_handlers[name]
                pack['requires'].extend(['npc-mission-attempt-v1', 'pack-npc-attempt-effects-v1',
                                         'npc-attempt-queue-selection-v1', 'npc-attempt-queue-selection-v2'])
                pack['behaviors']['queue'] = dict(
                    model['behaviors']['missions.npc-attempt-queue'], script='scripts/queue.lua')
                (path / 'scripts/queue.lua').write_text(
                    'return {select = function(count) assert(count == 2 and host.mission_type(2) == 3); '
                    f'return {slot} end}}', encoding='utf-8')
            if named or compatibility:
                alternate = dict(model['behaviors']['missions.npc-attempt'], script='scripts/alternate.lua')
                pack['behaviors']['attempt.alternate'] = alternate
                consume = 'true' if name.endswith('-reject') else 'false'
                (path / alternate['script']).write_text(f'return {{attempt = function() return {consume} end}}')
            write_json(path / 'manifest.json', pack)
            (path / 'scripts/flow.lua').write_text(
                'return {accepts=function(investigator) return investigator~="" end,'
                f'dispatch=function(investigator, deadline) {body}; return nil end}}', encoding='utf-8')
        if '--retained-only' in sys.argv:
            result=subprocess.run([str(binary),str(data),str(base),str(root),'scoped','--retained-only'],capture_output=True,text=True,timeout=90)
            assert result.returncode==0 and not result.stderr,result.stderr
            assert len(result.stdout.splitlines())==1,result.stdout
            print('Retained traced head publishes caught records and saved continuation')
            sys.exit(0)
        outputs=[]
        for name,flags in [('on',['--logging']),('off',[])]:
            result=subprocess.run([str(binary),str(data),str(base),str(root),name,*flags],capture_output=True,text=True,timeout=240)
            assert result.returncode==0,result.stderr
            assert all(marker not in result.stderr for marker in ['npc-attempt-private','ordinary-private-key']),result.stderr
            if flags:
                assert 'NPC attempt committed' in result.stderr and 'NPC trace lookup' in result.stderr,result.stderr
                assert all('outcome='+value in result.stderr for value in ['caught','admission-skipped','exhausted','empty']),result.stderr
                attempts = re.findall(r'NPC attempt committed .*?outcome=(\S+).*? event=(\d+)', result.stderr)
                assert len(attempts) == 21, result.stderr
                assert [outcome for outcome, _ in attempts[-2:]] == ['ignored', 'ignored']
                first = next(i for i, (outcome, _) in enumerate(attempts) if outcome == 'ignored')
                assert [outcome for outcome, _ in attempts[first:first + 3]] == ['ignored', 'caught', 'empty']
                sequences = [int(sequence) for _, sequence in attempts[first:first + 3]]
                assert sequences == list(range(sequences[0], sequences[0] + 3))
                assert re.search(r'outcome=retained .*consumed=0.*caught=1',result.stderr),result.stderr
                assert 'reason=passive-caught' in result.stderr and 'Active trace caught' not in result.stderr,result.stderr
                assert result.stderr.count('Player passive disconnect committed')==5,result.stderr
                assert re.search(r'Active trace stopped .*progress=1/2.*reason=passive-caught',result.stderr),result.stderr
            else:assert not result.stderr,result.stderr
            assert len(result.stdout.splitlines())==17 and all(re.fullmatch(r"[0-9a-f]{64}",line) for line in result.stdout.splitlines()),result.stdout
            outputs.append(result.stdout)
        assert outputs[0]==outputs[1],(outputs[0],outputs[1])
    print('NPC trace/caught ordering, world guards, queue removal, persistence, late rollback and diagnostic equality passed')
