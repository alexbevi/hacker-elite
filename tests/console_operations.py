# SPDX-License-Identifier: GPL-3.0-or-later
"""Console game policy and checked publication, independently of the command UI."""
import copy
import itertools
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack
from session_security_reset import fixtures


def run(binary, data, base):
    with tempfile.TemporaryDirectory(prefix='he console é ') as directory:
        root = Path(directory)
        fixtures(root, base)
        model = json.loads((base / 'manifest.json').read_text())
        bodies = {
            'custom': 'return {delete=function() return "inaccessible" end,erase=function(d) return false end,shutdown=function() return "reboot" end}',
            'changed': 'return {delete=function() return "ready" end,erase=function() host.replace_log(0,"Selected","Custom",7,9);return true end,shutdown=function() host.stop();return "kernel-missing" end}',
            'late': 'return {delete=function() return "ready" end,erase=function() host.format_files();error("console-private-marker") end,shutdown=function() host.stop();error("console-private-marker") end}',
            'false-write': 'return {delete=function() return "ready" end,erase=function() host.format_files();return false end,shutdown=function() host.stop();return "reboot" end}',
            'phase': 'return {delete=function() host.format_files();return "ready" end,erase=function() host.stop();return true end,shutdown=function() host.format_files();return "reboot" end}',
            'duplicate': 'return {delete=function() return "ready" end,erase=function() host.replace_log(0,"x","x",0,0);host.replace_log(0,"x","x",0,0);return true end,shutdown=function() host.stop();host.stop();return "kernel-missing" end}',
            'unknown': 'return {delete=function() return "success" end,erase=function() return false end,shutdown=function() return "kernel-missing" end}',
            'module': 'host.stop();return {}',
            'budget': 'return {delete=function() while true do end end,erase=function() return false end,shutdown=function() return "reboot" end}',
        }
        for name, source in bodies.items():
            folder = root / ('console-' + name)
            manifest = gameplay_pack(folder)
            manifest['dependencies'] = {'org.hackerelite.base': model['version']}
            manifest['requires'] += ['console-operations-v1']
            manifest['behaviors'] = {'rule': copy.deepcopy(model['behaviors']['world.console'])}
            manifest['behaviors']['rule']['script'] = 'scripts/flow.lua'
            manifest['replacements'] = {'org.hackerelite.base:world.console': 'rule'}
            write_json(folder / 'manifest.json', manifest)
            (folder / 'scripts/flow.lua').write_text(source)
        legacy = root / 'console-logs-legacy'
        manifest = gameplay_pack(legacy)
        manifest['dependencies'] = {'org.hackerelite.base': model['version']}
        manifest['requires'] += ['access-logs-v5']
        declaration = copy.deepcopy(model['behaviors']['world.access-logs'])
        declaration['exports'].pop('console')
        declaration['exports'].pop('file_row')
        declaration['script'] = 'scripts/flow.lua'
        manifest['behaviors'] = {'logs': declaration}
        manifest['replacements'] = {'org.hackerelite.base:world.access-logs': 'logs'}
        write_json(legacy / 'manifest.json', manifest)
        (legacy / 'scripts/flow.lua').write_text(behavior_script(base, 'world.access-logs').read_text())
        cases, expected = [], []

        def add(case, outcome=None, files=False, logs=False, stopped=False):
            cases.append(case)
            expected.append({'error': True} if outcome is None else dict(outcome=outcome, files=files, logs=logs, stopped=stopped))

        # Native gates: any enabled, unbypassed Proxy denies all commands;
        # Firewall denies USR deletion only. Disabled/bypassed systems are inert.
        for proxy, firewall, directory, empty in itertools.product(range(3), range(3), range(6), [False, True]):
            systems = [[kind, value != 0, value == 2] for kind, value in [(1, proxy), (2, firewall)]]
            outcome = 5 if proxy == 1 else 6 if directory == 2 and firewall == 1 else 2 if directory == 5 and empty else 1 if directory in [2, 3, 5] else 7
            add(dict(action=1, directory=directory, systems=systems, empty=empty), outcome)
        add(dict(action=2, directory=2), 3, files=True)
        add(dict(action=2, directory=3), 3, logs=True)
        add(dict(action=2, directory=3, full_bank=True), 3, logs=True)
        for deleted, proxy in itertools.product([False, True], [False, True]):
            add(dict(action=3, deleted=deleted, systems=[[1, proxy, False]]), 5 if proxy else 9 if deleted else 8, stopped=deleted and not proxy)
        for case in [dict(action=0), dict(action=4), dict(action=1, directory=6), dict(action=2, directory=5), dict(action=2, directory=2, files_known=False), dict(action=2, directory=3, logs_known=False), dict(action=1, directory=5, files_known=False), dict(action=1, cancelled=True)]:
            add(case)
        for action, directory, outcome in [(1, 2, 7), (2, 2, 4), (3, 5, 8)]:
            add(dict(provider='console-custom', action=action, directory=directory, deleted=True), outcome)
        for provider, action, directory in [('late',2,2),('late',3,5),('false-write',2,2),('false-write',3,5),('phase',1,2),('phase',2,2),('phase',3,5),('duplicate',2,3),('duplicate',3,5),('unknown',1,2),('unknown',3,5),('module',3,5),('budget',1,2)]:
            add(dict(provider='console-' + provider, action=action, directory=directory, deleted=True))
        write_json(root / 'console-queries.json', cases)
        for mode in ['console-query', 'console']:
            process = subprocess.run([str(binary), str(data), str(base), str(root), mode], capture_output=True, text=True, timeout=150)
            assert process.returncode == 0, process.stderr
            assert not process.stderr, process.stderr
            if mode == 'console-query':
                for case, want, actual in zip(cases, expected, json.loads(process.stdout), strict=True):
                    assert actual == want, (case, want, actual)
            else:
                print(process.stdout.strip())
        print(f'{len(cases)} default/custom console policy cases passed')


if __name__ == '__main__':
    run(*(Path(p).resolve() for p in sys.argv[1:4]))
