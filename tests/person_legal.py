# SPDX-License-Identifier: GPL-3.0-or-later
"""Selected legal candidates, native rank/RNG/news and atomic status effects."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from archive_probe import archive
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack
from tiff_probe import tiff

HEADLINES = {
    'innocent': ['Man arrested for Computer Crime', 'Police arrest suspect in Computer fraud crime', 'Federal agents arrest suspect in dawn raid'],
    'amateur': ['Amateur hacker caught and arrested', 'Federal Agents catch hacker red handed', 'Part-time hacker brought to justice'],
    'experienced': ['Experienced computer hacker finally caught', 'Federal Agents catch up with underground Hacker', 'High-ranked Uplink Agent arrested'],
    'leader': ['Hacker ring-leader arrested in dawn raid', "Police arrest hacker 'Demi-God'", 'Federal Agents pleased with arrest of hacker leader'],
}
IDENTITY = {
    'innocent': 'The man arrested, who has been named as {person}, has protested his innocence from the start, claiming he has no knowledge of Computers at all and could not have committed this crime.',
    'amateur': 'The man has been named by Federal Agents as {person}, and is on record with a history of small time computer crime.  Police who arrested him found Computer equipment and hardware for hacking in his house.  It is believed this man was a part-time employee of the underground hacker group Uplink-Corporation, where he went by the hacker alias of {alias}.',
    'experienced': "The man's real name is {person} and he is a well known player in the underground hacker scene.  It is believed he is a full-time freelance hacker, working for several organised groups including the well known Uplink-Corporation, where he went by the hacker alias of {alias}.",
    'leader': 'The man in question is {person} and he is a well established member of the secretive underground hacker movement Uplink-Corporation, where he worked behind the hacker alias of {alias}.  His rating is incredibly high, suggesting a long history of computer crime.  Police have had a file on this many for several years but have finally caught him red handed.',
}
CLOSING = {
    'innocent.0': 'The man will face court in a few months time for these crimes and could serve  several years in jail for this crime.',
    'innocent.1': 'This case will go to court and he may face some time in jail.  Friends and family today began a campaign to prove his innocence, claiming that he does not have the knowledge or equipment necessary to complete the crimes he is accused of.',
    'amateur': 'He may not get a chance to hack again however, as he could face up to ten years in prison.',
    'experienced': 'Police suspect this man of multiple computer crimes and as such it is believed he will serve between ten and fifteen years inprisonment, and most likely a life ban on the use of computers.',
    'leader': 'Due to the nature of his history, it is believed the prosecution may push for a life sentence for this man.  The courts are becoming increasingly hostile to hackers and they may decide to deal a heavy punishment to this hacker as a warning to others.',
}
OLD = dict(type=77, data1='old', data2='', headline='Old headline', details='Old details')


def reference(test):
    state = test.get('seed', 12345)
    def draw(count):
        nonlocal state
        state ^= state >> 13
        state ^= (state << 21) & 0xffffffff
        state ^= state >> 11
        return ((state * 0xDEADBF03) & 0x7fffffff) * count // (1 << 31)
    actor = test.get('actor', 'agent')
    person = {'player': 'PLAYER', 'mailbox': 'internal@Fixture Company.net'}.get(actor, 'Saved owner é')
    kind = test.get('event', 'arrest')
    warning = kind.endswith('warning')
    rank = test.get('rank', 3)
    changed = test.get('provider') == 'custom'
    status = test.get('status', 0) if warning or test.get('provider') == 'decline' else -7 if changed else 1 if kind == 'arrest' else 2
    admin = person if test.get('replace') else ''
    count = 4
    news = None if test.get('unknown_news') else [OLD]
    if not warning and test.get('provider') != 'decline' and test.get('replace') and status != 0:
        draw(1)
        admin = 'Fallback Lua' if test.get('fallback') else 'Zed'
        if test.get('fallback'): count += 1
    if kind == 'arrest' and test.get('provider') != 'decline':
        if changed:
            draw(1)
            item = dict(type=9, data1='Lua metadata', data2='', headline='Lua headline', details='Lua detail')
        else:
            group = 'innocent' if rank == 0 else 'amateur' if rank < 3 else 'experienced' if rank < 11 else 'leader'
            headline = HEADLINES[group][draw(3)]
            end = group + '.' + str(draw(2)) if rank == 0 else group
            alias = 'Agent' if actor == 'player' else 'CapturedAlias'
            reason = 'hacking into the Fixture Internal.\n' if test.get('newline') else 'Uplink public access system'
            details = 'Earlier today a man was arrested by Federal Agents for ' + reason + '\n\n'
            details += IDENTITY[group].format(person=person, alias=alias) + '\n\n' + CLOSING[end]
            item = dict(type=2, data1=person, data2=test.get('address') or ' ', headline=headline, details=details)
        news = [item, *news]
    return dict(after=state, status=status, administrator=admin, people=count, news=news)


def packs(root, base):
    dataset = root / 'scene-resources'
    dataset.mkdir()
    for name in ['data', 'graphics', 'loading', 'sounds', 'music', 'fonts']:
        members = []
        if name == 'graphics':
            members.append(('graphics/worldmaplarge_mask_defcon.tif', tiff(1, 1, 3, bytes([255] * 3))))
        (dataset / (name + '.dat')).write_bytes(archive(members))
    model = json.loads((base/'manifest.json').read_text())
    native = behavior_script(base, 'world.person-legal').read_text()
    custom = '''local calls=0
local function once() calls=calls+1;if calls~=1 then error('retained legal VM') end end
return {prepare=function(fresh) once();host.capture_news();return nil end,
resolve=function(kind) once();if kind=='arrest' or kind=='shot-by-feds' then host.status(-7) end
if kind=='arrest' then host.arrest_news() end;return nil end,
arrest=function() once();host.random(7,7);host.news(9,'Lua metadata','','org.example.legal:headline','org.example.legal:details');return nil end}'''
    variants = {
        'custom': custom,
        'newline': native,
        'prepare-old': native.replace('if new_world then', 'if true then'),
        'prepare-double': native.replace('host.capture_news()', 'host.capture_news();host.capture_news()'),
        'prepare-error': native.replace('host.capture_news()', 'host.capture_news();error("legal-private-marker")'),
        'prepare-instructions': native.replace('host.capture_news()', 'host.capture_news();while true do end'),
        'decline': native.replace('host.status(1)', '').replace('host.status(2)', '').replace('host.arrest_news()', ''),
        'module-error': 'error("legal-private-marker")',
        'module-host': 'host.capture_news()\n' + native,
        'late-status': native.replace('host.arrest_news()', 'error("legal-private-marker")'),
        'late-news': native.replace('host.arrest_news()', 'host.arrest_news();error("legal-private-marker")'),
        'late-warning': native.replace('local function resolve(kind)',
            'local function resolve(kind)\n    if kind == "arrest-warning" then while true do end end', 1),
        'double-status': native.replace('host.status(1)', 'host.status(1);host.status(2)'),
        'double-news': native.replace('host.arrest_news()', 'host.arrest_news();host.arrest_news()'),
        'bad-status': native.replace('host.status(1)', 'host.status(2147483648)'),
        'bad-random': native.replace('scaled_draw(3)', 'host.random(2,1)'),
        'bad-catalog': native.replace('prefix .. "headline."', '"org.example.legal:missing."'),
        'wrong-phase': native.replace('local rank = host.uplink()', 'host.status(1);local rank = host.uplink()'),
        'duplicate-argument': native.replace('host.text("details", "person", host.actor_name())', 'host.text("details", "person", host.actor_name());host.text("details", "person", "duplicate")'),
        'instructions': native.replace('local rank = host.uplink()', 'while true do end;local rank = host.uplink()'),
        'heap': native.replace('local rank = host.uplink()', 'local a={};for i=1,1000000 do a[i]=i end;local rank = host.uplink()'),
        'host-calls': native.replace('local rank = host.uplink()', 'for i=1,1000 do host.uplink_known() end;local rank = host.uplink()'),
        'missing-feature': native,
    }
    for name, source in variants.items():
        folder=root/name; manifest=gameplay_pack(folder)
        manifest.update(id='org.example.legal', dependencies={'hacker-elite':model['version']})
        if name != 'missing-feature': manifest['requires'].append('person-legal-v1')
        declaration=copy.deepcopy(model['behaviors']['world.person-legal']);declaration['script']='scripts/flow.lua'
        if name=='heap': declaration['limits']['instructions']=10000000
        manifest['behaviors']={'legal':declaration}
        manifest['replacements']={'hacker-elite:world.person-legal':'legal'}
        write_json(folder/'manifest.json',manifest);(folder/'scripts/flow.lua').write_text(source)

        write_json(folder/'locales/en.json',{'format_version':1,'locale':'en','messages':{
            'headline':'Lua headline','details':'Lua detail','reason':'hacking into the Fixture Internal.\n'}})
    for name, source in {
        'factory': "return {create=function(kind) host.world();local id=host.person('Fallback Lua',44,'10.20.30.40','10.20.30.40','10.20.30.40',1,2,true);host.person_status(id,0);host.capture_naming_pools('Lua','','');host.random(7,7);return id end}",
        'factory-limit': 'return {create=function(kind) while true do end end}',
    }.items():
        folder=root/name;manifest=gameplay_pack(folder)
        manifest.update(id='org.example.factory',dependencies={'hacker-elite':model['version']})
        manifest['requires'].append('person-factory-v1')
        declaration=copy.deepcopy(model['behaviors']['world.person-factory']);declaration['script']='scripts/flow.lua'
        manifest['behaviors']={'factory':declaration};manifest['replacements']={'hacker-elite:world.person-factory':'factory'}
        write_json(folder/'manifest.json',manifest);(folder/'scripts/flow.lua').write_text(source)

    folder=root/'birth-late-error';manifest=gameplay_pack(folder)
    manifest.update(id='org.example.birth-legal',dependencies={'hacker-elite':model['version']})
    manifest['requires'] += ['person-legal-v1','person-factory-v1']
    legal=copy.deepcopy(model['behaviors']['world.person-legal']);legal['script']='scripts/flow.lua'
    factory=copy.deepcopy(model['behaviors']['world.person-factory']);factory['script']='scripts/factory.lua'
    manifest['behaviors']={'legal':legal,'factory':factory}
    manifest['replacements']={'hacker-elite:world.person-legal':'legal','hacker-elite:world.person-factory':'factory'}
    write_json(folder/'manifest.json',manifest)
    (folder/'scripts/flow.lua').write_text(variants['late-news'])
    (folder/'scripts/factory.lua').write_text((root/'factory/scripts/flow.lua').read_text())

    for name in ('plot-status', 'plot-status-error', 'plot-status-fallback',
                 'plot-random-status', 'plot-random-status-error'):
        random_target = name.startswith('plot-random-')
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest['dependencies'] = {'hacker-elite': model['version']}
        manifest['requires'].append('plot-scene-v24' if random_target else 'plot-scene-v9')
        scene = copy.deepcopy(model['behaviors']['world.plot-scene'])
        scene['script'] = 'scripts/scene.lua'
        manifest['behaviors'] = {'scene': scene}
        manifest['replacements'] = {'hacker-elite:world.plot-scene': 'scene'}
        if name == 'plot-status-fallback' or random_target:
            manifest['requires'].append('person-factory-v1')
            manifest['behaviors']['factory'] = copy.deepcopy(factory)
            manifest['replacements']['hacker-elite:world.person-factory'] = 'factory'
            source = (root / 'factory/scripts/flow.lua').read_text()
            (folder / 'scripts/factory.lua').write_text(
                source.replace('host.person_status(id,0);', "assert(kind == 'agent');host.agent(id,'Fallback Alias',1);host.person_status(id,0);")
                if random_target else source)
        write_json(folder / 'manifest.json', manifest)
        source = '''return {run=function(date, act, scene)
            assert(act == 8 and scene == 1)
            host.random(7, 7)
            UPDATE
            host.random(8, 8)
            host.schedule_scene(date + 60, 8, 2)
            FAIL
            return nil
        end}'''
        update = '''assert(host.agent_count() == 0)
            assert(host.set_random_person_status(2) == 7)
            assert(host.set_random_person_status(2) > 9)
            assert(host.agent_count() == 1 and host.agent_status(1) == 2)''' if random_target else '''assert(host.agent_count() == 1 and host.agent_status(1) == 0)
            host.set_agent_status(1, 2)
            assert(host.agent_status(1) == 2)'''
        (folder / 'scripts/scene.lua').write_text(source.replace('UPDATE', update).replace(
            'FAIL', 'error("legal-private-marker")' if name.endswith('-error') else ''))


if __name__=='__main__':
    binary,data,base=(Path(value).resolve() for value in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='he legal ') as folder:
        root=Path(folder);packs(root,base)
        cases=[dict(rank=rank,seed=seed,replace=replacement) for rank in (0,1,2,3,10,11,2**31-1)
               for seed in (1,12345,2**32-1) for replacement in (False,True)]
        for actor in ('person','mailbox','player'):
            cases.append(dict(actor=actor,rank=0,replace=True))
        cases.append(dict(actor='player', raw_player=True, rank=1, replace=True))
        for event in ('arrest-warning','shot-by-feds-warning','shot-by-feds'):
            cases.append(dict(event=event,status=2,missing_actor=event.endswith('warning'),unknown_news=True))
        cases += [dict(status=status) for status in (1,2,-(2**31),2**31-1)]
        cases += [dict(provider='custom',replace=True),dict(provider='decline',unknown_news=True),dict(address='10.20.30.40'),
                  dict(provider='newline',newline=True)]
        cases += [dict(provider=name,event='arrest',replace=True,error=True) for name in (
            'module-error','module-host','late-status','late-news','double-status','double-news','bad-status','bad-random',
            'bad-catalog','wrong-phase','duplicate-argument','instructions','heap','host-calls','missing-feature')]
        cases += [dict(error=True,**change) for change in (
            dict(actor='person',unknown_rank=True),dict(unknown_alias=True),dict(actor='person',rank=1),dict(actor='mailbox',rank=1),
            dict(actor='person',rank=-(2**31)),dict(actor='person',rank=-1),
            dict(unknown_news=True),dict(full=True),dict(missing_actor=True),dict(address=''),dict(address='missing'),dict(cancelled=True),
            dict(fallback=True,replace=True),dict(provider='factory-limit',fallback=True,replace=True),
            dict(provider='birth-late-error',fallback=True,replace=True))]
        cases += [dict(rank=0,seed=3),dict(save='arrest'),dict(event='shot-by-feds',save='shot'),
                  dict(provider='factory',fallback=True,replace=True,save='fallback')]
        write_json(root/'cases.json',cases)
        result=subprocess.run([str(binary),str(data),str(base),str(root)],capture_output=True,text=True,timeout=150)
        assert result.returncode==0,result.stderr
        output=json.loads(result.stdout)
        for test,actual in zip(cases,output,strict=True):
            if test.get('error'):
                assert actual.get('error'),(test,actual)
                if test.get('provider') in ('instructions','factory-limit'): assert actual.get('failure')==1,(test,actual)
                if test.get('provider')=='heap': assert actual.get('failure')==2,(test,actual)
                if test.get('provider')=='host-calls': assert actual.get('failure')==3,(test,actual)
                if test.get('cancelled'): assert actual.get('failure')==4,(test,actual)
            else: assert actual==reference(test),(test,actual,reference(test))
        headlines={item['headline'] for result in output for item in result.get('news') or [] if item['type']==2}
        assert headlines=={value for group in HEADLINES.values() for value in group},headlines
        endings={name for result in output for item in result.get('news') or [] if item['type']==2
                 for name,value in CLOSING.items() if item['details'].endswith(value)}
        assert endings==set(CLOSING),endings
        subprocess.run([str(binary),str(data),str(base),str(root),'--restart'],check=True,timeout=30)
        print(f'{len(cases)} native/custom legal vectors, nested limits, rollback, preparation and fresh-process preservation passed')
