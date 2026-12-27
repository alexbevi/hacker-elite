# SPDX-License-Identifier: GPL-3.0-or-later
"""Independent per-unit native work/evidence oracle and selected-provider cases."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack

OUTCOMES=['unchanged','admitted','busy','empty','unsupported','removing','shifting','modified','compacted','finished','disconnected','lost-slot']


def entry(n, source='192.0.2.1'):
    value={'date':100+n,'source':source,'owner':'Owner '+str(n),'type':n+1,'suspicious':1,'data':['payload '+str(n),None,'private data']}
    return [copy.deepcopy(value),copy.deepcopy(value)]


def random_draw(seed, count):
    seed=seed or 1
    seed ^= seed >> 13
    seed ^= (seed << 21) & 0xffffffff
    seed ^= seed >> 11
    return seed, ((seed * 0xDEADBF03) & 0x7fffffff) * count // (1 << 31)


def preorder(addresses):
    def insert(node, key):
        if node is None: return [key,None,None]
        side=1 if key.encode()<node[0].encode() else 2
        node[side]=insert(node[side],key)
        return node
    root=None
    for key in addresses: root=insert(root,key)
    def walk(node):
        return [] if node is None else [node[0],*walk(node[1]),*walk(node[2])]
    return walk(root)


def oracle(case):
    logs=copy.deepcopy(case['bank'])
    phase,slot,cursor,required,completed,shift=case['work']
    seed=case['seed'] if case['operation']=='advance' else 0
    edits=[]
    outcome='unchanged'
    def present(n): return 0 <= n < len(logs) and logs[n][0] is not None
    if case['operation']=='target':
        target=case['value']
        if phase!=0: outcome='busy'
        elif case['version'] not in [1,2,3,4]: outcome='unsupported'
        elif not present(target) and (case['version']!=4 or not any(present(i) for i in range(target)) or
              not any(present(i) for i in range(max(0,target+1),len(logs)))): outcome='empty'
        else: slot,required,completed,outcome=target,60,0,'admitted'
    else:
        for _ in range(case['value']):
            if phase==0:
                if slot<0: break
                if present(slot): phase,outcome=1,'removing'
                else: phase,cursor,shift,outcome=2,slot,0,'shifting'
            elif phase==1:
                if not present(slot): phase,outcome=3,'lost-slot'; break
                if not case['connected']: outcome='disconnected'; break
                completed+=1
                if completed>=required:
                    old=logs[slot][0]
                    logs[slot][0]=None
                    edits.append([1,slot,-1])
                    if case['version']==4:
                        phase,cursor,shift,outcome=2,slot,0,'shifting'
                    else:
                        if case['version'] in [1,2]:
                            value={'date':old['date'],'source':'Unknown' if case['version']==1 else ' ',
                                   'owner':' ','type':-1,'suspicious':0,'data':[None,None,None]}
                            source=-1
                        else:
                            source=next((i for i,pair in enumerate(logs) if pair[0] and pair[0]['source']!='127.0.0.1'),-1)
                            if source>=0:
                                value=copy.deepcopy(logs[source][0]); value['date']=old['date']; value['suspicious']=0
                            else:
                                locations=preorder(case['locations']); seed,index=random_draw(seed,len(locations))
                                value={'date':old['date'],'source':locations[index],'owner':' ','type':1,'suspicious':0,'data':['Accessed File',None,None]}
                        logs[slot][0]=value; edits.append([0,slot,source])
                        if case['version']==3 and source==-1: edits.append([4,slot,-1])
                        phase,outcome=3,'modified'
            elif phase==2:
                if not case['connected']: outcome='disconnected'; break
                shift+=1
                if shift>20:
                    if cursor<len(logs)-1:
                        if present(cursor+1):
                            logs[cursor]=logs[cursor+1]; logs[cursor+1]=[None,None]; edits.append([2,cursor,cursor+1])
                        cursor+=1; outcome='shifting'
                    else:
                        logs.pop(); edits.append([3,len(logs),-1]); phase,outcome=3,'compacted'
                    shift=0
            else:
                phase,slot,required,completed,outcome=0,-1,0,0,'finished'; break
    return {'bank':logs,'work':[phase,slot,cursor,required,completed,shift],'seed':seed,'outcome':OUTCOMES.index(outcome),'edits':edits}


def vectors():
    dense=[entry(i) for i in range(5)]
    sparse=copy.deepcopy(dense); sparse[1][0]=None; sparse[3]=[None,None]
    fallback=[entry(i,'127.0.0.1') for i in range(4)]
    cases=[]
    def add(bank,version,value,work=None,operation='advance',connected=True,locations=None,seed=123):
        case={'bank':bank,'work':work or [0,-1,0,0,0,0],'version':version,'value':value,'operation':operation,
              'connected':connected,'locations':locations or ['5.0.0.0','3.0.0.0','7.0.0.0','4.0.0.0','2.0.0.0'],'seed':seed}
        case['expected']=oracle(case); cases.append(case)
    for bank in [dense,sparse,[],[[None,entry(0)[1]]]]:
        for version in [1,2,3,4,5,1.5]:
            for slot in [-1,0,1,3,4,8]: add(bank,version,slot,operation='target')
    for version in [1,2,3,4]:
        add(dense,version,2,[1,0,0,60,1,0],operation='target')
        for bank in [dense,sparse,fallback]:
            for units in [0,1,59,60,61,62,81,82,102,103,145,146,200]:
                add(bank,version,units,[0,2,0,60,0,0])
            for phase in [0,1,2,3]:
                add(bank,version,2,[phase,2,2,60,59,20],connected=False)
    for phase in [1,2]:
        for units in [0,1,20,21,22,42,63,100]: add(sparse,4,units,[phase,1,1,60,59,0])
    for version in [1,2,3,4]:
        for seed in [0,1,42,0xffffffff]: add(fallback,version,1,[1,2,0,60,59,0],seed=seed)
    maximum=[entry(i,'127.0.0.1') for i in range(4096)]
    add(maximum,3,1,[1,4095,0,60,59,0],seed=42)
    add(maximum,3,1,[1,4095,0,60,59,0],seed=42,locations=['9'*20+f'{i:03d}' for i in range(512)])
    add(maximum,4,90000,[0,0,0,60,0,0])
    # No work units can alter an idle tool, even with a large CPU allocation.
    add(dense,1,2147483647)
    return cases


def sync_lua_vectors(cases, *, write=False):
    path = Path(__file__).parent / 'lua/game/software/log_deleter_test.lua'
    start = '-- Oracle vectors begin.\n'
    end = '-- Oracle vectors end.\n'
    before, rest = path.read_text(encoding='utf-8').split(start, 1)
    current, after = rest.split(end, 1)

    def compact(value):
        return json.dumps(value, separators=(',', ':'))

    banks = {}
    rows = {'target': [], 'advance': []}
    for case in cases:
        if len(case['bank']) == 4096:
            continue
        encoded_bank = compact(case['bank'])
        bank_id = banks.setdefault(encoded_bank, len(banks) + 1)
        inputs = {key: value for key, value in case.items() if key not in ('bank', 'expected')}
        expected = case['expected']
        candidate = [expected['work'], expected['outcome'], expected['edits']]
        row = f'  {{{bank_id}, {json.dumps(compact(inputs))}, {json.dumps(compact(candidate))}}},\n'
        rows[case['operation']].append(row)

    generated = 'local banks = {\n' + ''.join(f'  {json.dumps(bank)},\n' for bank in banks) + '}\n'
    for operation, vectors in rows.items():
        generated += f'local {operation}_vectors = {{\n' + ''.join(vectors) + '}\n'
    if write:
        path.write_text(before + start + generated + end + after, encoding='utf-8')
    else:
        assert current == generated, 'Run python3 tests/log_deleter.py --write-lua-vectors'


def fixtures(root,base):
    model=json.loads((base/'manifest.json').read_text())
    default=behavior_script(base, 'tasks.log-deleter').read_text()
    scripts={
        'custom':default.replace('slot,60,0','slot,2,0').replace('"Unknown"','"Replacement"'),
        'suppress':'return {target=function() return nil end,advance=function() host.publish(1,0,0,1,1,0,"unchanged");return nil end}',
        'fresh':'local n=0; return {target=function() n=n+1; host.publish(0,0,0,n,0,0,"admitted");return nil end,advance=function() return nil end}',
        'module-host':'host.clear(0);'+default,
        'target-edit':'return {target=function() host.clear(0) end,advance=function() end}',
    }
    for name,body in {
        'missing':'',
        'duplicate':'host.publish(1,0,0,60,59,0,"unchanged");host.publish(1,0,0,60,59,0,"unchanged")',
        'invalid-phase':'host.publish(4,0,0,60,59,0,"unchanged")',
        'invalid-slot':'host.publish(1,4096,0,60,59,0,"unchanged")',
        'invalid-outcome':'host.publish(1,0,0,60,59,0,"private")',
        'late-error':'host.clear(0);host.random(0,1);host.publish(3,0,0,60,60,0,"modified");error("log-deleter-private-marker")',
        'clear-outside':'host.clear(-1)',
        'shift-occupied':'host.shift(0)',
        'grow':'host.resize(4096)',
        'set-original':'host.set_data(0,0,"private")',
        'budget':'while true do end',
        'heap':'local s=string.rep("x",64000000);error(s)',
        'wrong-result':'host.publish(1,0,0,60,59,0,"unchanged");return true',
    }.items(): scripts[name]='return {target=function() end,advance=function() '+body+' end}'
    for name in ['feature','schema','signature','extra-export']: scripts[name]=default
    for name,source in scripts.items():
        folder=root/name; manifest=gameplay_pack(folder)
        if name!='feature': manifest['requires'].append('log-deleter-v1')
        manifest['dependencies']={'hacker-elite':model['version']}
        declaration=copy.deepcopy(model['behaviors']['tasks.log-deleter']); declaration['script']='scripts/flow.lua'
        if name=='schema': declaration['state_schema']=1
        if name=='signature': declaration['exports']['target']['arguments']=['integer']
        if name=='extra-export': declaration['exports']['extra']=declaration['exports']['target']
        manifest['behaviors']={'deleter':declaration};manifest['replacements']={'hacker-elite:tasks.log-deleter':'deleter'}
        write_json(folder/'manifest.json',manifest);(folder/'scripts/flow.lua').write_text(source)


if __name__=='__main__':
    cases = vectors()
    if sys.argv[1:] == ['--write-lua-vectors']:
        sync_lua_vectors(cases, write=True)
        sys.exit(0)
    sync_lua_vectors(cases)
    adapter_cases = [cases[0], *(case for case in cases if case['expected']['edits'])]
    binary,data,base=(Path(p).resolve() for p in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='he log deletion ') as folder:
        root=Path(folder);write_json(root/'vectors.json',adapter_cases);fixtures(root,base)
        result=subprocess.run([str(binary),str(data),str(base),str(root)],capture_output=True,text=True,timeout=90)
        assert 'log-deleter-private-marker' not in result.stdout+result.stderr
        print(result.stdout,end='');assert result.returncode==0,result.stderr
