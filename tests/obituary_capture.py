# SPDX-License-Identifier: GPL-3.0-or-later
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack


if __name__ == '__main__':
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    model = json.loads((base/'manifest.json').read_text())
    balance = 'return {prepare=function(new)return nil end,balance=function()return 10000001 end}'
    obituary = '''return {evaluate=function()
host.capture(host.fact('balance'),host.fact('uplink'),host.fact('neuromancer'),host.fact('special_missions'),
 host.fact('lives_ruined'),host.fact('systems_destroyed'),host.fact('high_security_hacks'),
 host.fact('uplink_score')+host.fact('gateway_value'))
return nil end}'''
    with tempfile.TemporaryDirectory(prefix='he obituary capture ') as directory:
        root = Path(directory)
        for name, sources in {
            'balance': {'world.player-financial': balance},
            'both': {'world.player-financial': balance, 'world.obituary': obituary},
            'balance-error': {'world.player-financial': balance.replace('return 10000001', 'error("private-capture-error")')},
            'balance-budget': {'world.player-financial': balance.replace('return 10000001', 'while true do end')},
            'obituary-error': {'world.obituary': obituary.replace('return nil', 'error("private-capture-error")')},
            'obituary-budget': {'world.obituary': 'return {evaluate=function()while true do end end}'},
        }.items():
            folder = root/name
            manifest = gameplay_pack(folder)
            manifest['dependencies'] = {'org.hackerelite.base': model['version']}
            manifest['requires'] += ['player-financial-v1','obituary-v1']
            manifest['behaviors'] = {}
            manifest['replacements'] = {}
            for index, (target, source) in enumerate(sources.items()):
                entry = 'replacement'+str(index)
                declaration = copy.deepcopy(model['behaviors'][target])
                declaration['script'] = 'scripts/'+entry+'.lua'
                manifest['behaviors'][entry] = declaration
                manifest['replacements']['org.hackerelite.base:'+target] = entry
                (folder/declaration['script']).write_text(source)
            write_json(folder/'manifest.json',manifest)
        result = subprocess.run([str(binary),str(data),str(base),str(root)],capture_output=True,text=True,timeout=90)
        assert all(secret not in result.stdout+result.stderr for secret in ['private-capture-key','private-capture-error'])
        assert result.returncode == 0, result.stderr
        print(result.stdout,end='')
