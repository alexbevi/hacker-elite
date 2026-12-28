# SPDX-License-Identifier: GPL-3.0-or-later
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack

if __name__ == '__main__':
    binary,data,base = (Path(p).resolve() for p in sys.argv[1:4])
    model=json.loads((base/'manifest.json').read_text())
    mail=behavior_script(base, 'world.mail').read_text().replace('process = function(event)',
        'process = function(event) do host.ratings(900,-16,13,4,13);return "processed" end',1)
    with tempfile.TemporaryDirectory(prefix='he robbery dispatch ') as directory:
        root=Path(directory)
        for name,target,source in [
            ('custom','bank.robbery-outcome','return {resolve=function()host.clear(7,-3);return nil end}'),
            ('unsupported','bank.robbery-outcome','return {resolve=function()host.unsupported();return nil end}'),
            ('failure','bank.robbery-outcome','return {resolve=function()if host.amount()==2 then error("dispatch-private-error") end host.clear(150,0);return nil end}'),
            ('skipped-event','events.bank-robbery',
             'return {accepts=function() return true end, dispatch=function() return nil end}'),
            ('legacy-event','events.bank-robbery',
             'return {accepts=function() return true end, dispatch=function() '
             'assert(host.reschedule == nil); host.apply(); return nil end}'),
            ('changed-event','events.bank-robbery',
             """local amount = [[{"amount":500]]
             return {
                 accepts=function(payload) return payload:sub(1, #amount) == amount end,
                 dispatch=function(payload)
                     host.resolve_bank_robbery([[{"amount":501]] .. payload:sub(#amount + 1))
                     return nil
                 end
             }"""),
            ('duplicate-event','events.bank-robbery',
             'return {accepts=function() return true end, dispatch=function(payload) '
             'host.resolve_bank_robbery(payload); host.apply(); return nil end}'),
            ('reselected','bank.robbery','return {evaluate=function(...)return "caught" end}'),
            ('mail-first','world.mail',mail),
        ]:
            path=root/name; manifest=gameplay_pack(path)
            manifest['dependencies']={'hacker-elite':model['version']}
            manifest['requires'] = [
                feature for feature in model['requires'] if feature not in ('views-v1', 'desktop-forms-v1')
            ]
            declaration=copy.deepcopy(model['behaviors'][target]);declaration['script']='scripts/rule.lua'
            declaration.pop('one_shot', None)
            (path/declaration['script']).write_text(source)
            manifest['behaviors']={'rule':declaration}
            manifest['replacements']={'hacker-elite:'+target:'rule'}
            write_json(path/'manifest.json',manifest)
        result=subprocess.run([str(binary),str(data),str(base),str(root)],capture_output=True,text=True,timeout=180)
        assert all(secret not in result.stdout+result.stderr for secret in ['dispatch-private-key','dispatch-private-error'])
        assert result.returncode==0,result
        print(result.stdout,end='')
