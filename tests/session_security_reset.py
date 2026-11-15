# SPDX-License-Identifier: GPL-3.0-or-later
"""Checked reset publication, connection handoff and fresh-process records."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from archive_probe import archive
from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack
from security_reset import computer, reference, WORDS


def fixtures(root, base):
    dataset = root / 'dataset'
    dataset.mkdir()
    for name in ['data', 'graphics', 'loading', 'sounds', 'music', 'fonts']:
        entries = [('data/wordlist.txt', WORDS), ('data/lua-reset.txt', b'lua')] if name == 'data' else []
        (dataset / f'{name}.dat').write_bytes(archive(entries))
    model = json.loads((base / 'manifest.json').read_text())
    reset = (base / 'scripts/security_reset.lua').read_text()
    security = (base / 'scripts/world_security.lua').read_text()
    custom = '''local function f(lost)
host.password(1,host.account_index(1,"reader"),"Lua reset β");host.enable(1,1)
if lost then host.lost_login(1) end;host.random(7,7);return nil end
return {sweep=function()return f(false)end,disconnect=function(c)return f(true)end,
next_deadline=function(d,i)return d+7 end}'''
    scripts = {
        'custom': ('world.security-reset', 'security-reset-v1', custom),
        'paths': ('world.security-reset', 'security-reset-v1', reset.replace('data/wordlist.txt', 'data/lua-reset.txt')),
        'reset-error': ('world.security-reset', 'security-reset-v1', reset.replace('host.enable_all(i)', 'host.enable_all(i);error("reset-publication-private-marker")')),
        'module': ('world.security-reset', 'security-reset-v1', 'error("reset-publication-private-marker")'),
        'bypass': ('world.security', 'world-security-v6', 'local saw_disabled=false\n' + security.replace(
            'if host.has_computer() then', 'if host.has_computer() then\nif host.system_count()>0 and not host.system_enabled(0) then saw_disabled=true end').replace(
            'host.system_bypassed(i))', 'host.system_bypassed(i) or (i==2 and not saw_disabled))')),
    }
    for name in ['describe-error', 'describe-shape', 'describe-meta']:
        source = 'local saw_disabled=false\n' + security
        source = source.replace('if host.has_computer() then', '''if host.has_computer() then
if host.system_count()>0 then
 if not host.system_enabled(0) then saw_disabled=true
 elseif saw_disabled then ''' + ('error("reset-publication-private-marker")' if name == 'describe-error' else '') + ''' end
end''')
        if name == 'describe-shape':
            source = source.replace('for i = 0, host.system_count() - 1 do',
                'if saw_disabled and host.system_enabled(0) then host.system(9,1,true,false) end\nfor i = 0, host.system_count() - 1 do')
        if name == 'describe-meta':
            source = source.replace('host.trace_speed(), host.trace_action())',
                'host.trace_speed()+(saw_disabled and host.system_count()>0 and host.system_enabled(0) and 1 or 0), host.trace_action())')
        scripts[name] = ('world.security', 'world-security-v6', source)
    for name, (target, feature, source) in scripts.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest['requires'].append(feature)
        manifest['dependencies'] = {'org.hackerelite.base': model['version']}
        declaration = copy.deepcopy(model['behaviors'][target])
        declaration['script'] = 'scripts/flow.lua'
        manifest['behaviors'] = {'rule': declaration}
        manifest['replacements'] = {f'org.hackerelite.base:{target}': 'rule'}
        write_json(folder / 'manifest.json', manifest)
        (folder / 'scripts/flow.lua').write_text(source)
    seed = 12345
    for _ in range(12):
        seed ^= seed >> 13
        seed ^= (seed << 21) & 0xffffffff
        seed ^= seed >> 11
    write_json(root / 'expected.json', {
        'default': reference([computer()], 12345),
        'social': reference([computer(type=0, address='653.76.235.432')], 12345),
        'paths': reference([computer()], 12345, words=b'lua'),
        'caught': reference([computer()], seed),
        'multiple': reference([computer(0, name='Fixture Public', type=1, systems=[]),
                               computer(1, name='Fixture Internal'), computer(2, name='A Peer', type=4)], 12345),
    })


def run(command):
    result = subprocess.run(command, capture_output=True, text=True, timeout=150)
    assert 'reset-publication-private-marker' not in result.stdout + result.stderr
    print(result.stdout, end='', flush=True)
    assert result.returncode == 0, result.stderr


if __name__ == '__main__':
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='hacker élite reset publication ') as directory:
        root = Path(directory)
        fixtures(root, base)
        command = [str(binary), str(data), str(base), str(root)]
        run(command)
        before = {str(p.relative_to(root)): (p.read_bytes(), p.stat().st_mtime_ns)
                  for folder in root.glob('*-saved') for p in folder.rglob('*') if p.is_file()}
        assert before
        run([*command, 'restart'])
        assert before == {str(p.relative_to(root)): (p.read_bytes(), p.stat().st_mtime_ns)
                          for folder in root.glob('*-saved') for p in folder.rglob('*') if p.is_file()}, 'Reset restore saved implicitly'
