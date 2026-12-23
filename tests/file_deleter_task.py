# SPDX-License-Identifier: GPL-3.0-or-later
import copy
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import write_json, message
from catalog_selection_fixture import translation_fixture
from desktop import fixtures
from gameplay_pack_fixture import behavior_script, gameplay_pack
from tiff_probe import tiff


if __name__ == '__main__':
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='hacker élite deletion task ') as directory:
        root = Path(directory)
        fixtures(root, base)
        for name,width,height in [('userid',220,120),('proceed',80,15),('proceed_h',80,15),('proceed_c',80,15)]:
            (root/f'graphics/{name}.tif').write_bytes(tiff(width,height,3,bytes([30,60,90])*width*height))
        (root/'graphics/software/del.tif').write_bytes(tiff(20,15,3,bytes([80,160,30])*20*15))
        model = json.loads((base/'manifest.json').read_text())
        default = behavior_script(base, 'tasks.file-deleter').read_text()
        for name in ['custom','provider-error']:
            folder = root/name
            manifest = gameplay_pack(folder)
            manifest['dependencies'] = {'org.hackerelite.base':model['version']}
            manifest['requires'].append('file-deleter-v1')
            declaration = copy.deepcopy(model['behaviors']['tasks.file-deleter'])
            declaration['script'] = 'scripts/flow.lua'
            manifest['behaviors'] = {'deleter':declaration}
            manifest['replacements'] = {'org.hackerelite.base:tasks.file-deleter':'deleter'}
            source = default.replace('size * 9','size * 2 + 1').replace('completed + units','completed + units * 3')
            if name == 'provider-error': source = default.replace('host.publish(next, next >= required)','host.publish(next,true);error("deletion-private-marker")')
            write_json(folder/'manifest.json',manifest)
            (folder/'scripts/flow.lua').write_text(source)
        folder = root / 'defrag-custom'
        pack = gameplay_pack(folder)
        pack['dependencies'] = {'org.hackerelite.base': model['version']}
        pack['requires'].append('file-defrag-v1')
        rule = copy.deepcopy(model['behaviors']['files.defrag'])
        rule['script'] = 'scripts/flow.lua'
        pack['behaviors'] = {'defrag': rule}
        pack['replacements'] = {'org.hackerelite.base:files.defrag': 'defrag'}
        write_json(folder/'manifest.json', pack)
        (folder/'scripts/flow.lua').write_text('return {required=function() return 1 end, scan=function() return 1 end}')
        manifest,_ = translation_fixture(root/'bad-caption',namespace='org.hackerelite.base',locale='en',
            messages={'file-deleter.ui.status.finished':message('\U0010ffff')},replaces=['file-deleter.ui.status.finished'])
        manifest['dependencies'] = {'org.hackerelite.base':model['version']}
        write_json(root/'bad-caption/manifest.json',manifest)
        resources = os.environ.get('HE_DELETION_UI_RETAIL_ROOT',str(root))
        layout = os.environ.get('HE_DELETION_UI_RETAIL_LAYOUT','macos')
        for resume in [[],['default'],['custom']]:
            result = subprocess.run([str(binary),str(root),str(data),str(base),
                str(Path(__file__).parent/'fixtures/calendar-fallback.ttf'),resources,layout,*resume],
                cwd=root,capture_output=True,text=True,timeout=180)
            assert 'deletion-private-marker' not in result.stdout+result.stderr
            print(result.stdout,end='')
            assert result.returncode == 0,result.stderr
