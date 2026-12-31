# SPDX-License-Identifier: GPL-3.0-or-later
"""Deferred destruction claims, atomic effects and saved rule selection."""
import copy
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
from archive_probe import archive
from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack
from tiff_probe import tiff


def fixtures(root, base, case=None):
    dataset = root / 'dataset'
    dataset.mkdir()
    for name in ['data','graphics','loading','sounds','music','fonts']:
        entries = [('data/wordlist.txt',b'amber birch cedar dawn ember')] if name == 'data' else []
        if name == 'graphics':
            entries = [('graphics/worldmaplarge_mask_defcon.tif',tiff(1,1,3,bytes([255,255,255])))]
        (dataset / (name+'.dat')).write_bytes(archive(entries))
    model = json.loads((base/'manifest.json').read_text())
    mail = (base/model['behaviors']['world.mail']['script']).read_text()
    record = '            if kind == 8 and outcome == "completed" then host.record_destruction(i) end'
    query = 'if host.contains(host.body(), host.claim_description(i)) then outcome = host.remove_computer_result(i)'
    assert mail.count(record) == mail.count(query) == 1
    variants = {
        'progress-custom': [('world.mission-progress', 'mission-progress-v1',
                            'return {advance=function(counter,current) assert(counter=="systems-destroyed"); return current+3 end}')],
        'progress-out-of-range': [('world.mission-progress', 'mission-progress-v1',
                                  'return {advance=function() return 2147483648 end}')],
        'custom-query': [('missions.remove-computer','remove-computer-mission-v1','return {evaluate=function()return "completed" end}')],
        'query-error': [('missions.remove-computer','remove-computer-mission-v1','error("remove-computer-private-query")')],
        'late-query-error': [('missions.remove-computer','remove-computer-mission-v1','return {evaluate=function(a)if a=="10.20.30.40" then error("remove-computer-private-query")end return "completed" end}')],
        'custom-pay': [('world.mail','world-mail-v15',mail.replace('local amount, body = payment, "completed.full"','local amount, body = payment + 17, "completed.full"'))],
        'legacy-parent': [('world.mail','world-mail-v14',mail)],
        'missing-counter': [('world.mail','world-mail-v15',mail.replace(record,''))],
        'duplicate-counter': [('world.mail','world-mail-v15',mail.replace(record,record.replace('host.record_destruction(i)','host.record_destruction(i);pcall(host.record_destruction,i)')))],
        'partial-counter': [('world.mail','world-mail-v15',mail.replace(record,'            if kind == 8 then host.record_destruction(i) end'))],
        'late-parent-error': [('world.mail','world-mail-v15',mail.replace(record,record+'\n            error("remove-computer-private-parent")'))],
    }
    variants['swallowed-query'] = [*variants['query-error'],('world.mail','world-mail-v15',mail.replace(query,
        'if host.contains(host.body(), host.claim_description(i)) then pcall(host.remove_computer_result,i);return "processed"'))]
    body = 'host.remove_computer_result(0);host.record_destruction(0);return "processed"'
    variants['unconsumed-counter'] = [('world.mail','world-mail-v15',
        'local m=(function()\n'+mail+'\nend)();local p=m.process;m.process=function(e)if e=="recipient" then '+body+' end;return p(e)end;return m')]
    variants['user-custom'] = [('missions.remove-user', 'remove-user-mission-v1',
        'return {evaluate=function(name) for i=0,host.news_count()-1 do if host.news_type(i)==3 and host.news_target(i)==name then return "completed" end end return "awaiting-news" end}')]
    variants['user-query-error'] = [('missions.remove-user', 'remove-user-mission-v1',
        'return {evaluate=function()error("remove-computer-private-user-query")end}')]
    variants['user-missing-counter'] = [('world.mail', 'world-mail-v16',
        mail.replace('            if kind == 10 then host.record_life_ruined(i) end', ''))]
    variants['user-legacy-parent'] = [('world.mail', 'world-mail-v15', mail)]
    variants['frame-custom'] = [('missions.frame-user', 'frame-user-mission-v1',
        'return {evaluate=function(name,crime,address) assert(crime=="FINANCIAL"); for i=0,host.news_count()-1 do '
        'if host.news_type(i)==4 and host.news_target(i)==name and host.news_related(i)==address then '
        'return "completed" end end return "awaiting-news" end}')]
    variants['frame-query-error'] = [('missions.frame-user', 'frame-user-mission-v1',
        'return {evaluate=function()error("remove-computer-private-frame-query")end}')]
    variants['frame-missing-counter'] = [('world.mail', 'world-mail-v17',
        mail.replace('if outcome == "completed-destruction" then host.record_destruction(i) end', ''))]
    variants['frame-legacy-parent'] = [('world.mail', 'world-mail-v16', mail)]
    for name, replacements in variants.items():
        folder = root/name
        pack = gameplay_pack(folder)
        pack['id'] = 'org.example.destruction-'+name
        pack['dependencies'] = {'hacker-elite':model['version']}
        pack['behaviors'],pack['replacements'] = {},{}
        for index,(target,feature,source) in enumerate(replacements):
            pack['requires'].append(feature)
            key='rule'+str(index)
            rule=copy.deepcopy(model['behaviors'][target]);rule['script']='scripts/'+key+'.lua'
            pack['behaviors'][key]=rule;pack['replacements']['hacker-elite:'+target]=key
            (folder/rule['script']).write_text(source)
        write_json(folder/'manifest.json',pack)
    vectors=json.loads((Path(__file__).parent/'fixtures/remove-computer-mail.json').read_text())
    if case:
        vectors['cases']=[row for row in vectors['cases'] if row['name']==case]
        assert len(vectors['cases'])==1,case
    write_json(root/'vectors.json',vectors)
    shutil.copyfile(Path(__file__).parent/'lua/scenarios/mission_progress.lua', root/'mission_progress.lua')


if __name__=='__main__':
    binary,data,base=[Path(p).resolve() for p in sys.argv[1:4]]
    case=None
    if len(sys.argv)>4:
        assert len(sys.argv)==6 and sys.argv[4]=='--case'
        case=sys.argv[5]
    with tempfile.TemporaryDirectory(prefix='he destruction mail ') as directory:
        root=Path(directory);fixtures(root,base,case);outputs=[]
        for mode in ['run','logging','restart']:
            result=subprocess.run([str(binary),str(data),str(base),str(root),mode],capture_output=True,text=True,timeout=300)
            assert result.returncode==0,result.stderr
            assert 'remove-computer-private' not in result.stdout+result.stderr
            if mode!='restart':outputs.append(result.stdout)
        assert outputs[0]==outputs[1],'Diagnostics changed destruction outcomes or RNG'
    print('Destruction and person claims, native order, signed payments, rollback, diagnostics and saved continuation passed')
