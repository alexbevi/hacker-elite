# SPDX-License-Identifier: GPL-3.0-or-later
import copy
import json
import os
import shutil
from pathlib import Path
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack
from obituary_screen import fixtures
from tiff_probe import tiff

if __name__ == '__main__':
    binary,data,base = (Path(x).resolve() for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='he seizure ending ') as directory:
        root=Path(directory)
        fixtures(root,base)
        pressed=root/'graphics/mainmenu/exitgame_c.tif'
        pressed.parent.mkdir(parents=True,exist_ok=True)
        pressed.write_bytes(tiff(40,40,3,bytes((20,220,50))*1600))
        model=json.loads((base/'manifest.json').read_text())
        for name,source in {
            'declined': 'return {schedule=function(n)return nil end,warning=function(n)return -3 end,resolve=function()host.outcome("none",0,0);return nil end}',
            'forced': 'return {schedule=function(n)return nil end,warning=function(n)return 2 end,resolve=function()host.outcome(host.is_player() and \"disavow\" or \"none\",0,0);return nil end}',
            'failure': 'return {schedule=function(n)return nil end,warning=function(n)return 5 end,resolve=function()error("private-seizure-error") end}',
        }.items():
            folder=root/name; manifest=gameplay_pack(folder)
            manifest['dependencies']={'org.hackerelite.base':model['version']}
            manifest['requires'].append('gateway-seizure-v1')
            declaration=copy.deepcopy(model['behaviors']['world.gateway-seizure'])
            declaration['script']='scripts/flow.lua'
            manifest['behaviors']={'seizure':declaration}
            manifest['replacements']={'org.hackerelite.base:world.gateway-seizure':'seizure'}
            write_json(folder/'manifest.json',manifest)
            (folder/'scripts/flow.lua').write_text(source)
        mail_source=(base/'scripts/world_mail.lua').read_text()
        for name,command in {
            'custom':'host.ratings(77,-9,6,4,11);return "processed"',
            'error':'host.ratings(77,-9,6,4,11);error("private-seizure-error")',
            'v8':'error("private-seizure-error")',
        }.items():
            folder=root/('escape-mail-'+name);manifest=gameplay_pack(folder)
            manifest['dependencies']={'org.hackerelite.base':model['version']}
            manifest['requires'].append('world-mail-v8' if name=='v8' else 'world-mail-v9')
            declaration=copy.deepcopy(model['behaviors']['world.mail']);declaration['script']='scripts/flow.lua'
            manifest['behaviors']={'mail':declaration};manifest['replacements']={'org.hackerelite.base:world.mail':'mail'}
            write_json(folder/'manifest.json',manifest)
            source=mail_source.replace('    if event == "gateway-escape" then',
                '    if event == "gateway-escape" then do '+command+' end',1)
            (folder/'scripts/flow.lua').write_text(source)
        result=subprocess.run([str(binary),str(root),str(data),str(base),
            str(Path(__file__).parent.resolve()/'fixtures/calendar-fallback.ttf')],
            capture_output=True,text=True,cwd=root,timeout=300,env=os.environ.copy())
        assert all(secret not in result.stdout+result.stderr for secret in ['ending-private-key','private-seizure-error'])
        print(result.stdout,end='')
        if result.returncode: raise RuntimeError(result.stderr)
        if destination:=os.environ.get('HACKER_ELITE_TEST_CAPTURE_DIR'):
            output=Path(destination);output.mkdir(parents=True,exist_ok=True)
            for picture in root.glob('disavowed-*.bmp'): shutil.copy2(picture,output/picture.name)
