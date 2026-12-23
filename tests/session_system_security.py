# SPDX-License-Identifier: GPL-3.0-or-later
"""Atomic canonical/derived system flags, authority and fresh-process retention."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack


def fixtures(root, base):
    model = json.loads((base / 'manifest.json').read_text())
    security = behavior_script(base, 'world.security').read_text()
    emit = 'host.system(host.system_type(i), host.system_level(i), host.system_enabled(i), host.system_bypassed(i))'
    variants = {
        'suppressed': security.replace('elseif event == "trace-request" then begin_trace()',
                                      'elseif event == "trace-request" then active=false'),
        'bypass': security.replace(emit, emit.replace('host.system_bypassed(i)', 'host.system_bypassed(i) or i==5')),
        'event-error': security.replace('elseif event == "systems-changed" then',
                                       'elseif event == "systems-changed" then error("system-private-marker")'),
        'event-rng': security.replace('elseif event == "systems-changed" then',
                                     'elseif event == "systems-changed" then host.random31()'),
        'describe-error': security.replace('if host.has_computer() then',
            'if host.has_computer() then if host.system_count()>0 and not host.system_enabled(0) then error("system-private-marker") end'),
        'describe-shape': security.replace('host.computer(host.computer_type(), host.trace_speed(), host.trace_action())',
            'host.computer(host.computer_type(), host.trace_speed(), host.trace_action()); if host.system_count()>0 and not host.system_enabled(0) then host.system(1,1,true,false) end'),
        'describe-flags': security.replace(emit, emit.replace('host.system_enabled(i)', 'true')),
        'describe-meta': security.replace('host.computer(host.computer_type(), host.trace_speed(), host.trace_action())',
            'host.computer(host.computer_type(), host.trace_speed()+(host.system_count()>0 and not host.system_enabled(0) and 1 or 0), host.trace_action())'),
    }
    for name, source in variants.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest['requires'].append('world-security-v10')
        manifest['dependencies'] = {'org.hackerelite.base': model['version']}
        declaration = copy.deepcopy(model['behaviors']['world.security']); declaration['script'] = 'scripts/flow.lua'
        manifest['behaviors'] = {'security': declaration}
        manifest['replacements'] = {'org.hackerelite.base:world.security': 'security'}
        write_json(folder / 'manifest.json', manifest)
        (folder / 'scripts/flow.lua').write_text(source)
    for name, source in {
        'custom': '''return {required=function(s,n) return 1 end,
advance=function(s,r,c,u,v) host.disable(3);host.publish(17,"failed",true);return nil end}''',
        'module': 'error("system-private-marker")',
    }.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest['requires'].append('proxy-disable-v1')
        manifest['dependencies'] = {'org.hackerelite.base': model['version']}
        declaration = copy.deepcopy(model['behaviors']['tasks.proxy-disable']); declaration['script'] = 'scripts/flow.lua'
        manifest['behaviors'] = {'proxy': declaration}
        manifest['replacements'] = {'org.hackerelite.base:tasks.proxy-disable': 'proxy'}
        write_json(folder / 'manifest.json', manifest)
        (folder / 'scripts/flow.lua').write_text(source)


def run(command):
    result = subprocess.run(command, capture_output=True, text=True, timeout=120)
    assert 'system-private-marker' not in result.stdout + result.stderr
    print(result.stdout, end='', flush=True)
    assert result.returncode == 0, result.stderr


if __name__ == '__main__':
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='hacker élite system security ') as directory:
        root = Path(directory)
        fixtures(root, base)
        command = [str(binary), str(data), str(base), str(root)]
        run(command)
        before = {str(p.relative_to(root)): (p.read_bytes(), p.stat().st_mtime_ns)
                  for home in root.glob('*-saved') for p in home.rglob('*') if p.is_file()}
        assert before, 'No explicit system save was checked'
        run([*command, 'restart'])
        assert before == {str(p.relative_to(root)): (p.read_bytes(), p.stat().st_mtime_ns)
                          for home in root.glob('*-saved') for p in home.rglob('*') if p.is_file()}, 'System restore wrote saved profiles'
