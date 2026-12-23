# SPDX-License-Identifier: GPL-3.0-or-later
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack


def replacement(root, base, source, **changes):
    manifest = gameplay_pack(root)
    model = json.loads((base/'manifest.json').read_text())
    manifest['dependencies'] = {'org.hackerelite.base': model['version']}
    manifest['requires'].append('player-financial-v1')
    declaration = copy.deepcopy(model['behaviors']['world.player-financial'])
    declaration['script'] = 'scripts/flow.lua'
    declaration.update(changes)
    manifest['behaviors'] = {'financial': declaration}
    manifest['replacements'] = {'org.hackerelite.base:world.player-financial':'financial'}
    write_json(root/'manifest.json', manifest)
    (root/'scripts/flow.lua').write_text(source, encoding='utf-8')


if __name__ == '__main__':
    binary,data,base = (Path(x).resolve() for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='hacker élite player financial ') as directory:
        root = Path(directory)
        default = behavior_script(base, 'world.player-financial').read_text()
        replacement(root/'reverse',base,'''return {
prepare=function(new)
 for i=host.account_count()-1,0,-1 do host.link(i) end
 return nil
end,
balance=function() return -77 end}''')
        replacement(root/'context',base,'''return {
prepare=function(new)
 assert(host.financial_known() and not host.links_known())
 assert(host.account_count()==1)
 assert(host.account_bank(0)~='' and host.account_number(0)>=0)
 host.link(0)
 assert(not host.links_known())
 if new then return nil end
 return nil
end,
balance=function()
 assert(host.links_known() and host.linked_count()==1)
 return host.account_balance(host.linked_account(0))
end}''')
        replacement(root/'construction',base,'''return {
prepare=function(new)
 if new then
  for i=host.account_count()-1,0,-1 do host.link(i) end
 end
 return nil
end,
balance=function() return 0 end}''')
        for name, source in {
            'fresh': 'local n=0;return {prepare=function(new)return nil end,balance=function() n=n+1;return n end}',
            'duplicate': 'return {prepare=function(n) host.link(0);host.link(0);return nil end,balance=function() return 0 end}',
            'partial': 'return {prepare=function(n) host.link(0);return nil end,balance=function() return 0 end}',
            'late': 'return {prepare=function(n) host.link(0);error("private-financial-error") end,balance=function() return 0 end}',
            'index': 'return {prepare=function(n) host.link(-1);return nil end,balance=function() return 0 end}',
            'module': 'host.account_count();'+default,
            'write-balance': 'return {prepare=function(n)return nil end,balance=function() host.link(0);return 0 end}',
            'overflow': 'return {prepare=function(n)return nil end,balance=function() return 2147483648 end}',
            'wrong': 'return {prepare=function(n)return nil end,balance=function() return "0" end}',
            'loop': 'return {prepare=function(n) while true do end end,balance=function() while true do end end}',
        }.items(): replacement(root/name,base,source)
        result = subprocess.run([str(binary),str(data),str(base),str(root)],capture_output=True,text=True,timeout=90)
        assert 'private-financial-error' not in result.stdout+result.stderr
        assert 'player-financial-private-key' not in result.stdout+result.stderr
        print(result.stdout,end='')
        if result.returncode: raise RuntimeError(result.stderr)
