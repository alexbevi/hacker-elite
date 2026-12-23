# SPDX-License-Identifier: GPL-3.0-or-later
"""Selected password-only authority and atomic native access-log publication."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack


def fixtures(root, base):
    model = json.loads((base/'manifest.json').read_text())
    auth = behavior_script(base, 'world.authentication').read_text()
    marker = 'if host.password_known() and code == host.password_code() then host.grant("Admin", 1)'
    prefix = 'password = function(code)'
    variants = {
        'custom': auth.replace(marker, 'if code == "replacement-input" then host.grant("Lua é", 7)'),
        'late-error': auth.replace(marker, 'if true then host.grant("Admin",1);error("password-private-provider")'),
        'missing': auth.replace(marker, 'if false then host.grant("Admin",1)').replace(
            'else host.deny() end\n        return nil\n    end,\n    permits', 'end\n        return nil\n    end,\n    permits'),
        'duplicate': auth.replace(marker, marker+';host.deny()'),
        'account-host': auth.replace(prefix, prefix+' host.account_count()'),
        'unknown-host': auth.replace(prefix, prefix+' host.cypher_known()'),
        'wrong-result': auth.replace(prefix, prefix+' host.deny(); do return true end'),
        'module-host': 'host.password_code()\n'+auth,
        'budget': auth.replace(prefix, prefix+' while true do end'),
        'signature': auth, 'schema': auth, 'feature': auth,
    }
    logs = behavior_script(base, 'world.access-logs').read_text()
    variants.update({
        'custom-log': logs.replace('host.route_address(last - 1), 1, 0, host.password_text()',
                                   'host.route_address(last - 1), 42, 0, host.password_text()'),
        'log-error': logs.replace('password = password,', 'password = function() password();error("password-private-log") end,'),
        'log-scope': logs.replace('local function password()', 'local function password() host.login_text("password-private-input",1)'),
        'no-security-event': behavior_script(base, 'world.security').read_text().replace(
            'local function evaluate(event, now, name, active, cursor, deadline, monitor, index, scan_due, flagged, next_update)',
            'local function evaluate(event, now, name, active, cursor, deadline, monitor, index, scan_due, flagged, next_update)\n'
            'if event=="login" or event=="systems-changed" then error("password-private-security") end'),
    })
    for name, source in variants.items():
        target = 'world.access-logs' if name.startswith('log-') or name=='custom-log' else 'world.security' if name=='no-security-event' else 'world.authentication'
        feature = {'world.access-logs':'access-logs-v5', 'world.security':'world-security-v10', 'world.authentication':'world-authentication-v10'}[target]
        folder = root/name
        manifest = gameplay_pack(folder)
        manifest['dependencies'] = {'org.hackerelite.base':model['version']}
        manifest['requires'].append('world-authentication-v9' if name=='feature' else feature)
        declaration = copy.deepcopy(model['behaviors'][target])
        if target=='world.access-logs':
            declaration['exports'].pop('console')
            declaration['exports'].pop('file_row')
        declaration['script'] = 'scripts/flow.lua'
        if name=='signature':declaration['exports']['password']['arguments'] = ['integer']
        if name=='schema':declaration['state_schema'] = 1
        manifest['behaviors'] = {'rule':declaration}
        manifest['replacements'] = {'org.hackerelite.base:'+target:'rule'}
        write_json(folder/'manifest.json',manifest)
        (folder/'scripts/flow.lua').write_text(source)


if __name__=='__main__':
    binary,data,base = (Path(x).resolve() for x in sys.argv[1:])
    with tempfile.TemporaryDirectory(prefix='hacker élite password authority ') as folder:
        root = Path(folder);fixtures(root,base);outputs = []
        for mode,flags in [('off',[]),('on',['--logging'])]:
            home = root/mode;home.mkdir()
            command = [str(binary),str(data),str(base),str(home)]
            result = subprocess.run([*command,*flags],capture_output=True,text=True,timeout=180)
            assert result.returncode==0,result.stderr
            assert 'password-private' not in result.stderr and 'Password authentication accepted' not in result.stderr,result.stderr
            if flags:
                assert 'Access logs committed event=password' in result.stderr,result.stderr
                assert 'appended=1 marked=0 scope=handled' in result.stderr,result.stderr
                assert 'provider=org.example.flow:rule' in result.stderr,result.stderr
            else:assert not result.stderr,result.stderr
            outputs.append(result.stdout)
            files = lambda: {p.name:(p.read_bytes(),p.stat().st_mtime_ns) for p in (home/'default').iterdir() if p.is_file()}
            before = files()
            restarted = subprocess.run([*command,'--restart'],capture_output=True,text=True,timeout=60)
            assert restarted.returncode==0,restarted.stderr
            assert files()==before,'Restored password authority rewrote persisted bytes/timestamps'
        assert outputs[0]==outputs[1],'Diagnostics changed saved password evidence or RNG'
    print('Password authority, exact native logs, selected replacements, rollback and changed-provider restart passed')
