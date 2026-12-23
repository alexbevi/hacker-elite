# SPDX-License-Identifier: GPL-3.0-or-later
"""Installed security-disabling task, checked flags and native C++ controls."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from desktop import fixtures
from gameplay_pack_fixture import behavior_script, gameplay_pack
from catalog_fixture import write_json, message
from catalog_selection_fixture import translation_fixture
from tiff_probe import tiff


if __name__ == '__main__':
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    firewall = "--firewall" in sys.argv
    tool = "firewall" if firewall else "proxy"
    with tempfile.TemporaryDirectory(prefix='hacker élite security task ') as directory:
        root = Path(directory)
        fixtures(root, base)
        (root/'graphics/software/go.tif').write_bytes(tiff(20,15,3,bytes([80,160,30])*20*15))
        for name, width, height in [('userid',220,120),('proceed',80,15),('proceed_h',80,15),('proceed_c',80,15)]:
            (root/f'graphics/{name}.tif').write_bytes(tiff(width,height,3,bytes([30,60,90])*width*height))
        model = json.loads((base/'manifest.json').read_text())
        scripts = {
            'custom': '''return {
required=function(s,n)return s=="analyze" and 2 or 3 end,
advance=function(s,r,c,u,v)
 local n=c+2
 if n<r then host.publish(n,"progress",false)
 elseif s=="analyze" then host.publish(n,"ready",false)
 else if host.system_count()>1 then host.disable(1) end;host.publish(n,"succeeded",false) end
 return nil
end}''',
            'late-error': '''return {required=function(s,n)return 1 end,
advance=function(s,r,c,u,v)
 if s=="analyze" then host.publish(1,"ready",false);return nil end
 host.disable(0);error("proxy-task-private-marker") end}''',
        }
        for name, source in scripts.items():
            folder = root/name
            manifest = gameplay_pack(folder)
            manifest['requires'].append(tool+'-disable-v1')
            manifest['dependencies'] = {'org.hackerelite.base': model['version']}
            declaration = copy.deepcopy(model['behaviors']['tasks.'+tool+'-disable'])
            declaration['script'] = 'scripts/flow.lua'
            manifest['behaviors'] = {'rule': declaration}
            manifest['replacements'] = {'org.hackerelite.base:tasks.'+tool+'-disable': 'rule'}
            write_json(folder/'manifest.json', manifest)
            (folder/'scripts/flow.lua').write_text(source)
        folder = root/'initialized-local-trace'
        manifest = gameplay_pack(folder)
        manifest['requires'].append('world-security-v10')
        manifest['dependencies'] = {'org.hackerelite.base': model['version']}
        declaration = copy.deepcopy(model['behaviors']['world.security'])
        declaration['script'] = 'scripts/flow.lua'
        manifest['behaviors'] = {'rule': declaration}
        manifest['replacements'] = {'org.hackerelite.base:world.security': 'rule'}
        source = behavior_script(base, 'world.security').read_text()
        marker = 'local function evaluate(event, now, name, active, cursor, deadline, monitor, index, scan_due, flagged, next_update)\n'
        assert source.count(marker) == 1
        source = source.replace(marker, marker + ''' if host.route_size()==1 then
 host.random31();host.publish(true,0,deadline,monitor,index,scan_due,flagged,next_update,false,1);return nil end
''')
        write_json(folder/'manifest.json', manifest)
        (folder/'scripts/flow.lua').write_text(source)
        manifest, _ = translation_fixture(root/'bad-caption', namespace='org.hackerelite.base', locale='en',
            messages={tool+'-disable.ui.status.failed': message('\U0010ffff')}, replaces=[tool+'-disable.ui.status.failed'])
        manifest['dependencies'] = {'org.hackerelite.base': model['version']}
        write_json(root/'bad-caption/manifest.json', manifest)
        command = [str(binary), str(root), str(data), str(base), str(Path(__file__).parent/'fixtures/calendar-fallback.ttf')]
        if firewall: command.append('--firewall')
        def snapshot():
            return {str(p.relative_to(root)): (p.read_bytes(), p.stat().st_mtime_ns)
                    for folder in root.glob('*-saved') for p in folder.rglob('*') if p.is_file()}
        for mode in ([], ['restart']):
            before = snapshot()
            result = subprocess.run([*command, *mode], cwd=root, capture_output=True, text=True, timeout=180)
            print(result.stdout, end='', flush=True)
            assert 'proxy-task-private-marker' not in result.stdout+result.stderr
            assert result.returncode == 0, result.stderr
            if mode:
                assert snapshot() == before, 'Security-tool restore wrote storage'
